# flightlog tasarımı

Durum: yapı 2026-12-25'te onaylandı. "Benim kararım" etiketli maddeler uygulayıcının seçimidir, itiraza açıktır.

## Amaç

ArduPilot uçuş logları (`.bin`, DataFlash) ikili dosyalardır; açınca okunmaz. `flightlog` bu logları sıfırdan çözer,
mesajları listeler, CSV'ye döker ve uçuş özeti çıkarır. İhtiyaçtan doğdu, herkes kullanabilsin diye yayınlanıyor.

## Hedefler (v0.1.0)

1. Logu tek geçişte, sabit bellekle okuyan çözücü. Bozuk baytta yeniden senkronize olur, atlanan baytı sayar.
2. `flightlog info <log>`: mesaj tipleri, adetleri, alan adları.
3. `flightlog export <log> <TİP> [-o dosya.csv]`: seçilen mesajı CSV'ye döker. `-o` yoksa standart çıktıya yazar.
4. `flightlog summary <log> [--json]`: araç türü, uçuş süresi, en yüksek irtifa, en yüksek yer hızı, mesafe, mod
   değişimleri, hatalar, en düşük batarya voltajı, en düşük uydu sayısı.
5. `tools/plot.py`: irtifa, hız, batarya ve GPS rotası grafiklerini PNG olarak çizer.
6. Çözücünün çıktısı gerçek bir SITL logunda pymavlink ile sayısal olarak birebir aynıdır.
7. Her push'ta GitHub Actions derler ve testleri çalıştırır.

## Hedef olmayanlar

ULog ve `.tlog` okuma, sağlık kontrolleri, mmap, ROS2, pybind11, terminal arayüzü. README'de yol haritası olarak yazılır.

## Başarısızlık sayılacaklar

- Az özellik değil, yanlış sayı. Emin olunamayan değer "yok" olarak gösterilir, uydurulmaz.
- README'de doğru olmayan bir iddia (ölçülmemiş hız, elle yazılmamış çekirdek için "elle yazdım").

## Kısıtlar

- C++17, CMake ≥ 3.20, GCC ≥ 11 veya Clang ≥ 16. Çalışma zamanında dış kütüphane yok; testlerde yalnızca Catch2 v3.16.1.
- Tüm tanımlayıcılar İngilizce. Her sınıf, metot, üye, parametre ve değişkenin tanımlandığı yerde Türkçe açıklama yorumu.
- Tipler `PascalCase`, metot ve değişkenler `camelCase`, özel üyeler `sonuAltÇizgili_`, sabitler `kSabit`.
- Lisans MIT.

## Yaklaşımlar

| Yaklaşım | Artısı | Eksisi |
|---|---|---|
| **Akan okuyucu + tüketiciler (seçilen)** | Sabit bellek; format bilgisi tek yerde; analizler birbirinden bağımsız | Birkaç ek arayüz |
| Tüm logu belleğe alıp sorgulamak | En basit analiz kodu | Bellek log boyutuyla büyür |
| Şablon ağırlıklı, derleme zamanı çözücü | Daha hızlı olabilir | Şema zaten çalışma anında gelir; okunması zor |

## Mimari

```text
ByteSource ─→ ByteCursor ─→ DataflashReader ─→ Message ─→ MessageConsumer
 (dosya/bellek) (tampon)      ├ FormatTable                 ├ MessageCatalog → info
                              └ FieldDecoder                ├ CsvExporter    → export
                                                            └ Analyzer'lar   → SummaryReport → metin / JSON
```

| Parça | Tek sorumluluğu |
|---|---|
| `ByteSource` | Bayt verir. `FileByteSource` ve testler için `MemoryByteSource` |
| `ByteCursor` | Küçük tampon üzerinde ileri bakma ve ilerleme |
| `FieldDecoder` | Tek alanın baytlarını `FieldValue`'ya çevirir |
| `FormatTable` | FMT mesajlarından tip numarası → düzen tablosu kurar |
| `DataflashReader` | Başlık arama, gövdeyi çözme, yeniden senkronizasyon |
| `Message` | Formattan bağımsız: ad, alan adları, değerler |
| `MessageConsumer` | `onMessage(const Message&)`: mesaj alan her şeyin arayüzü |
| `SummaryContributor` | `contribute(SummaryReport&)`: özete satır ekleyen her şeyin arayüzü |
| `SummaryReport` | Genel satır listesi; yazıcılar analizleri tanımaz |
| `Command` | Bir alt komut. `main.cpp` yalnızca komutları kaydeder |

SOLID karşılığı: S yukarıdaki tablo; O yeni analiz = yeni sınıf + tek kayıt satırı, yazıcılara dokunulmaz; L her
`LogReader` aynı sözleşmeye uyar; I `MessageConsumer` ile `SummaryContributor` ayrıdır (CSV yazıcısı özet bilmez);
D komutlar `LogReader`'ı dışarıdan verilen bir fabrika fonksiyonuyla alır.

## DataFlash kuralları

Kaynak: ArduPilot `AP_Logger/LogStructure.h` ve pymavlink `DFReader.py`.

- Mesaj: `0xA3 0x95`, 1 bayt tip, gövde. Sayılar küçük uçlu (little-endian); baytlar kaydırılarak birleştirilir, bu
  yüzden sonuç bilgisayarın bayt sırasına bağlı değildir.
- FMT: tip 128, toplam 89 bayt. Gövde: tip (1), toplam uzunluk (1), ad (4), format (16), virgüllü alan adları (64).
  Okuyucu FMT'nin düzenini başlangıçta bilir.
- 21 alan tipi: `a b B g h H i I f d n N Z c C e E L M q Q`. `c C e E` 100'e, `L` 10 000 000'a **bölünür** (çarpılmaz;
  pymavlink ile aynı sonucu veren budur).
- `a`: 32 adet `int16`. `n N Z`: ilk `\0`'da biten 4/16/64 baytlık metin. UTF-8 değilse Latin-1 kabul edilip UTF-8'e çevrilir.
- Bilinmeyen tip veya başlık yoksa bir bayt ilerlenir ve bayt "atlandı" sayılır.
- FMT uzunluğu 3'ten küçükse kayıt reddedilir. Uzunluk alan tiplerinin toplamıyla uyuşmuyorsa veya tip karakteri
  bilinmiyorsa o tipin mesajları uzunluğu kadar atlanır ve "çözülemedi" sayılır.
- FMT dışındaki bir mesajın bittiği yerde yeni başlık ya da dosya sonu yoksa mesaj güvenilmez sayılır ve atlanır.
- Dosya mesajın ortasında biterse okuma hatasız durur, `truncated` işaretlenir. Sonda başlığa yetmeyen 1-2 bayt kalırsa
  bunlar "atlandı" sayılır.

## Özet kuralları

| Değer | Kural |
|---|---|
| Araç türü | `MSG` metninde `ArduCopter`/`APM:Copter`, `ArduPlane`, `ArduRover`/`Rover`; yoksa `SYSID_SW_TYPE` parametresi |
| Uçuş süresi | Arm → disarm aralıklarının toplamı (`ARM`, yoksa `EV` 10/11). Log arm durumunda biterse son zamana kadar. İlk bilgi disarm ise, 2 s'den uzun boşluk içermeyen önceki kayıt da uçuştur. Arm bilgisi yoksa "yok" |
| Diğer sayılar | Yalnızca uçuş sırasındaki mesajlardan; arm bilgisi yoksa logun tamamından |
| En yüksek irtifa | `POS.RelHomeAlt`; hiç yoksa `BARO.Alt`. Kaynak adı raporda yazar |
| En yüksek yer hızı | 3B kilitli (`Status` ≥ 3) `GPS.Spd` |
| Mesafe | 3B kilitli GPS noktaları arası haversine, R = 6 371 000 m. Son kabul edilen noktaya 1 m'den yakın nokta gürültü sayılıp atlanır (benim kararım) |
| Mod değişimleri | `MODE` zamanı + ad; aynı modun yinelenen kaydı atlanır. Ad, araç türüne göre tablodan; bulunamazsa `MODE_<numara>` |
| Hatalar | `ERR` zamanı, `Subsys`, `ECode`. ECode 0 "düzeldi" demektir, yine listelenir |
| En düşük voltaj | `BAT.Volt`, eski sürümlerde `CURR.Volt` (tam sayıysa santivolt); 0'dan büyük değerler |
| En düşük uydu | 3B kilitli `GPS.NSats` |

- Çoklu sensör: ilk geçerli ölçümü veren sensörün mesajları kullanılır. Sensör alanı `I`, `Inst` veya `Instance`.
- Alan adları sürüme göre değişebilir; adaylar tek dosyada (`field_aliases.hpp`) durur.
- Zaman `TimeUS`'tan, eski loglarda `TimeMS`'ten (GPS'te `T`) gelir, saniye olarak gösterilir. Logda hiç bulunmayan değer metinde `-`, JSON'da `null` olur.

## Hatalar ve çıkış kodları

0 başarı, 1 çalışma hatası (dosya yok, mesaj tipi yok, geçerli DataFlash mesajı yok), 2 kullanım hatası. Hatalar standart
hataya Türkçe yazılır. `-o` giriş dosyasını gösteriyorsa yazılmaz, hata verilir. Bozuk log hata değildir: sonuç
gösterilir, atlanan bayt sayısı uyarı olarak standart hataya yazılır.

## Doğrulama

- Birim testleri: her alan tipi için elle hazırlanmış baytlar; bozuk, kesik ve çöp veri.
- Altın test: 1-2 MB'lık SITL logu ve pymavlink'ten bir kez üretilmiş CSV'ler repoda durur. C++ testi Python istemez.
  Sayılar `double` olarak tam eşit, metinler bayt bayt eşit olmalıdır.
- SITL uçuşu bilinen bir yol izler: 30 m kalkış, 50 m kenarlı kare, RTL. Özet bu değerlerle karşılaştırılır.
- CI: GCC, Clang ve ayrı bir ASan + UBSan işi.

## Commit standardı

```text
<tür>(<kapsam>): <Türkçe, emir kipinde, en çok 72 karakter>

Neden:
- ...
Ne değişti:
- ...
Doğrulama:
- <çalıştırılan komut ve sonucu>
```

Türler: `feat fix test docs build ci refactor chore`. Kapsamlar: `core dataflash analysis export cli tools repo`.
