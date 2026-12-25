# flightlog

[![CI](https://github.com/YousefHUT/flightlog/actions/workflows/ci.yml/badge.svg)](https://github.com/YousefHUT/flightlog/actions/workflows/ci.yml)

ArduPilot uçuş loglarını (`.bin`, DataFlash) sıfırdan çözüp uçuş özeti, CSV ve grafik çıkaran C++17 komut satırı aracı.

![Örnek SITL uçuşunun irtifa, hız, batarya ve rota grafikleri](docs/images/sitl_flight.png)

```console
$ flightlog summary tests/data/sitl_small.bin
Araç                  Copter
Uçuş süresi           103.21 s
En yüksek irtifa      30.03 m
İrtifa kaynağı        POS
En yüksek yer hızı    9.53 m/s
Mesafe                204.12 m
En düşük voltaj       12.60 V
En düşük uydu sayısı  10

Mod değişimleri
  42.49 s  GUIDED
  93.25 s  LOITER
  98.40 s  RTL

Hatalar
  yok
```

## Neden var?

İHA projelerinde uçuştan sonra "ne kadar uçtu, ne kadar yükseldi, hangi modda ne oldu?" sorularını tek komutla
cevaplama ihtiyacından doğdu. Başkalarının da işine yarayabileceği için açık kaynak olarak yayınlandı.

## Kurulum

C++17 derleyicisi (GCC 11+ veya Clang 16+), CMake 3.20+ ve Git gerekir. Linux'ta denendi; Windows ve macOS denenmedi.

```bash
git clone https://github.com/YousefHUT/flightlog.git
cd flightlog
cmake -B build
cmake --build build -j 4
```

Program `build/flightlog` olarak oluşur. Sisteme kurmak istersen: `cmake --install build --prefix ~/.local`

## Kullanım

| Komut | Ne yapar? |
|---|---|
| `flightlog info <log>` | Mesaj tiplerini, adetlerini ve alan adlarını listeler |
| `flightlog export <log> <TİP> [-o dosya.csv]` | Seçilen mesajı CSV'ye döker |
| `flightlog summary <log> [--json]` | Uçuş özetini çıkarır |

```bash
build/flightlog info tests/data/sitl_small.bin
build/flightlog export tests/data/sitl_small.bin GPS -o gps.csv
build/flightlog summary tests/data/sitl_small.bin --json
```

Grafik çizmek için Python 3 ve matplotlib gerekir:

```bash
python3 tools/plot.py tests/data/sitl_small.bin -o ucus.png
```

Çıkış kodları: `0` başarı, `1` dosya veya log sorunu, `2` yanlış kullanım. Bozuk veya yarım kalmış log hata sayılmaz:
okunabilen kısım gösterilir, atlanan bayt sayısı uyarı olarak yazılır.

### Özetteki değerler nasıl hesaplanıyor?

- **Yalnızca uçuş:** motorlar arm edilmişken kaydedilen veriler kullanılır. Logda arm bilgisi yoksa logun tamamı.
- **Uçuş süresi:** motorların arm edilmiş olduğu süre. Havada kalınan süre değildir.
- **İrtifa:** kalkış noktasına göre (`POS`), o yoksa barometreden (`BARO`).
- **Hız, mesafe, uydu:** yalnızca 3B GPS kilidi varken. 1 metreden kısa hareketler GPS gürültüsü sayılır.
- **Çift GPS veya batarya:** ilk geçerli ölçümü veren sensör kullanılır.
- **`-` veya `null`:** bu değer logdan güvenle çıkarılamadı demektir. Tahmin yürütülmez.

## Mimari

```mermaid
flowchart LR
    source["ByteSource<br/>dosya veya bellek"] --> reader["DataflashReader<br/>formatı bilen tek parça"]
    reader --> message(["Message"])
    message --> catalog["MessageCatalog"] --> info["info"]
    message --> csv["CsvExporter"] --> export["export"]
    message --> analyzers["Analyzer'lar"] --> report["SummaryReport"] --> summary["summary<br/>metin veya JSON"]
```

Okuyucu log formatını bilir, gerisi bilmez. Bu yüzden yeni bir format yeni bir `LogReader`, yeni bir analiz yeni bir
`Analyzer` demektir; mevcut sınıflar değişmez, yenisi tek yerde listeye eklenir. Ayrıntılar: [mimari](docs/architecture.md), [kararlar](docs/decisions.md).

## DataFlash formatı, kısaca

1. Log art arda mesajlardan oluşur. Her mesaj `A3 95` ve bir baytlık tip numarasıyla başlar.
2. Format kendini tanımlar: 128 numaralı `FMT` mesajları diğer mesajların düzenini anlatır.
3. FMT gövdesi 86 bayttır: tip, toplam uzunluk, ad (4), alan tipleri (16), alan adları (64).
4. Her alan tipi tek harftir: `B` 1 baytlık, `H` 2 baytlık işaretsiz tam sayı, `f` 4 baytlık ondalıklı sayı...
5. Bazıları ölçeklidir: `c` 100'e, `L` (enlem/boylam) 10 milyona bölünür.
6. Örnek: `c` tipinde `D2 04` → `0x04D2` = 1234 → 12.34. Düşük anlamlı bayt önce gelir (little-endian).
7. Mesajların uzunluğu tipten bilindiği için sıradaki mesajın yeri hesaplanır.
8. Beklenen yerde `A3 95` yoksa veri bozuktur: ondan önceki mesaja da güvenilmez, bayt bayt ilerleyip yeni başlık aranır.

## Doğrulama

- **Altın test:** repodaki SITL logunda `GPS`, `MODE`, `BAT`, `BARO`, `POS`, `MSG` ve `PARM` mesajlarının 4.187 satırı,
  [pymavlink](https://github.com/ArduPilot/pymavlink) 2.4.50 çıktısıyla toleranssız karşılaştırılır.
- **Bilinen rota:** test uçuşu 30 m'ye kalkıp 50 m kenarlı bir kare çizer; özet bu değerlerle denetlenir.
- **Birim testleri:** 21 alan tipi, bozuk ve yarım loglar, rastgele veri. CI bunları GCC, Clang ve ASan + UBSan ile çalıştırır.

- **Gerçek loglar:** internette herkese açık 7 log (Copter 3.5, 3.6 ve 4.5, 2014'ten bir Plane) elle denendi. Bütün
  mesaj tiplerindeki 8,36 milyon hücre pymavlink ile birebir aynı çıktı. Bu loglar repoda değildir.

Bir logda sorun görürsen [bildir](https://github.com/YousefHUT/flightlog/issues). Loglar kalkış konumunu içerir,
paylaşmadan önce bunu düşün.

```bash
ctest --test-dir build --output-on-failure
```

## Performans

10,2 MB'lık, 255 bin mesajlık bir SITL logunda `summary` 0,09 saniye sürdü (AMD Ryzen 7 7735HS, Release derlemesi, 20
çalıştırmanın ortancası). Aynı logu pymavlink ile yalnızca okumak yaklaşık 1,1 saniye sürdü. Log tek geçişte okunur; bellek
kullanımı log boyutuyla büyümez.

## Örnek veri

Küçük test logu [`tests/data/sitl_small.bin`](tests/data/sitl_small.bin) içinde. Kendi simülatör logunu üretmek için:
[data/README.md](data/README.md).

## Sınırlar ve yol haritası

flightlog şu an yalnızca DataFlash `.bin` okur. Copter, Plane ve Rover dışındaki araçlarda modlar numarayla gösterilir.
Arm bilgisini loga yazmayan çok eski Plane sürümlerinde uçuş süresi `-` çıkar.

- [ ] ULog (PX4) okuyucusu
- [ ] MAVLink `.tlog` okuyucusu
- [ ] Sağlık kontrolleri: titreşim, EKF ve GPS uyarıları
- [ ] pybind11 ile Python bağlaması
- [ ] ROS 2 köprüsü

## Yapay zekâ kullanımı

Tasarım, kod ve testler Claude ile geliştirildi; yönü ve onayları ben verdim. Çözücünün çıktısı pymavlink ile doğrulandı.

## Lisans

[MIT](LICENSE)
