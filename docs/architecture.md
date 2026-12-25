# Mimari

Tek fikir: **okuyucu formatı bilir, gerisi bilmez.** Analizler ve dışa aktarıcılar yalnızca `Message` görür.

## Klasörler

| Klasör | İçinde ne var? | Neye bağlı? |
|---|---|---|
| `include/flightlog/` | Arayüzler ve ortak veri tipleri | Hiçbir şeye |
| `src/core/` | Bayt imleci, mesaj, metin kodlama, sayım | Arayüzler |
| `src/dataflash/` | DataFlash'a özgü her şey | Arayüzler, `core` |
| `src/analysis/` | Uçuş analizleri | Arayüzler |
| `src/export/` | CSV, JSON ve metin yazıcıları | Arayüzler, `core` |
| `src/cli/` | Alt komutlar; `application.cpp` hepsini bağlar | Hepsi |

## Bir mesajın yolu

1. `FileByteSource` dosyadan bayt okur, `ByteCursor` bunları 64 KiB'lik sabit bir tamponda tutar.
2. `DataflashReader` başlığı arar ve tip numarasını `FormatTable`'a sorar.
3. `FieldDecoder` her alanı `FieldValue`'ya çevirir; sonuç bir `Message` olur.
4. Mesaj bir `FMT` ise `FormatTable` yeni düzeni öğrenir.
5. `streamLog` mesajı sırayla bütün `MessageConsumer`'lara verir.
6. Log bitince her `Analyzer` bulduğunu `SummaryReport`'a ekler, bir `ReportWriter` raporu yazar.

## SOLID nerede?

| İlke | Koddaki karşılığı |
|---|---|
| Tek sorumluluk | Bayt okuma, düzen tablosu, alan çözme ve başlık arama ayrı sınıflar |
| Açık/kapalı | `SummaryReport` geneldir; yeni analiz eklenince yazıcılar değişmez |
| Yerine geçme | Her `LogReader` aynı sözleşmeye uyar: bozuk veri hata değildir, sayılır |
| Arayüz ayrımı | `CsvExporter` yalnızca `MessageConsumer`'dır, özet bilmez |
| Bağımlılığı ters çevirme | Komutlar okuyucuyu dışarıdan verilen bir fabrika fonksiyonuyla alır |

## Uçuş ve yer ayrımı

`FlightPhaseTracker` arm ve disarm kayıtlarından uçuşun ne zaman sürdüğünü bulur. `FlightOnlyAnalyzer` başka bir analizi
sarıp ona yalnızca uçuş sırasındaki mesajları verir; içteki analiz bundan habersizdir.

## Yeni bir analiz eklemek

1. `src/analysis/` içinde `Analyzer`'dan türeyen bir sınıf yaz: `onMessage` veriyi toplar, `contribute` rapora ekler.
2. `src/analysis/default_analyzers.cpp` listesine ve `CMakeLists.txt`'e ekle. Yalnızca uçuşa bakacaksa `makeFlightOnly`
   ile sar.
3. Alan adı sürüme göre değişiyorsa `field_aliases.hpp`'ye yaz.

## Yeni bir log formatı eklemek

1. `LogReader`'dan türeyen bir okuyucu yaz.
2. `src/cli/application.cpp` içindeki `openLogFile` fonksiyonunda dosyaya göre doğru okuyucuyu seç.

Analizler alan adlarını ArduPilot'a göre arar. ULog'un mesaj ve alan adları farklı olduğu için okuyucu ya bu adlara
çevirmeli ya da analizlere yeni adlar eklenmelidir.
