# flightlog Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ArduPilot DataFlash loglarını sıfırdan çözen, CSV'ye döken ve uçuş özeti çıkaran C++17 komut satırı aracı.

**Architecture:** `LogReader` her seferinde tek `Message` verir; DataFlash bilgisi yalnızca `src/dataflash/` içindedir. Mesajlar
`MessageConsumer` arayüzüyle tüketilir. Analizler genel bir `SummaryReport`'a satır ekler, yazıcılar analizleri tanımaz.

**Tech Stack:** C++17, CMake + Ninja, Catch2 v3.16.1, Python 3 (pymavlink 2.4.50, matplotlib; yalnızca araçlar için), GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-25-flightlog-design.md`

## Global Constraints

- C++17, CMake ≥ 3.20. Çalışma zamanında dış kütüphane yok.
- Tanımlayıcılar İngilizce; her sınıf, metot, üye, parametre ve değişkenin tanımında Türkçe açıklama yorumu.
- `PascalCase` tip, `camelCase` metot/değişken, `member_` özel üye, `kConstant` sabit. Ad alanı `flightlog`.
- Derleme bayrakları `-Wall -Wextra -Wpedantic`; uyarı bırakılmaz.
- Çıkış kodları: 0 başarı, 1 çalışma hatası, 2 kullanım hatası.
- Commit biçimi spec'teki "Commit standardı"; her commit'in "Doğrulama" bölümünde çalıştırılan komut yazar.
- **Aşama sonunda dur.** Yusuf onaylamadan sonraki aşamaya geçme.
- Görev 1'den sonra proje codebase-memory ile indekslenir; kod araması önce oradan yapılır.

Ortak test komutu (aşağıda **TEST**): `cmake --build build && ctest --test-dir build --output-on-failure -j 8`

## Review Focus

1. Boş dosya veya DataFlash olmayan dosya: çökme yok, "geçerli DataFlash mesajı bulunamadı", çıkış 1 → Görev 6.
2. Elektrik kesilmesiyle yarım kalmış log: okunan kısım gösterilir, çıkış 0 → Görev 5.
3. `export log.bin GPS -o log.bin`: log ezilmez, çıkış 1 → Görev 7.
4. Çift GPS/batarya: mesafe ve voltaj tek sensörden → Görev 10.
5. Kapalı alanda, GPS kilidi olmayan uçuş: hız, mesafe, uydu "-"; 0 değil → Görev 10 ve 12.

---

# Aşama A: çözücü

### Task 1: Proje iskeleti ve Message

**Files:**
- Create: `CMakeLists.txt`, `.gitignore`, `LICENSE`, `.github/workflows/ci.yml`, `include/flightlog/message.hpp`, `src/core/message.cpp`
- Test: `tests/CMakeLists.txt`, `tests/test_message.cpp`

**Interfaces — Produces:**
```cpp
using FieldValue = std::variant<std::int64_t, std::uint64_t, double, std::string, std::vector<std::int16_t>>;
struct MessageSchema { std::string name; std::vector<std::string> fieldNames; };
class Message {
public:
    Message() = default;
    Message(std::shared_ptr<const MessageSchema> schema, std::vector<FieldValue> values);
    const MessageSchema& schema() const;
    const std::string& name() const;
    const std::vector<FieldValue>& values() const;
    const FieldValue* find(std::string_view fieldName) const;          // yoksa nullptr
    std::optional<double> number(std::string_view fieldName) const;    // metin/dizi ise nullopt
    std::optional<std::string> text(std::string_view fieldName) const; // sayı ise nullopt
};
```
CMake hedefleri: `flightlog_core` (statik), `flightlog_cli` (çıktı adı `flightlog`), `flightlog_tests`. Seçenek `FLIGHTLOG_SANITIZE`.

- [ ] **Step 1:** CMake iskeleti; Catch2 `FetchContent` ile `v3.16.1`, `catch_discover_tests`.
- [ ] **Step 2:** Başarısız test, `{"BAT", {"Volt","Name"}}` şeması ve `{12.5, "ana"}` değerleriyle:
```cpp
CHECK(message.name() == "BAT");
CHECK(message.number("Volt") == 12.5);
CHECK(message.text("Name") == "ana");
CHECK_FALSE(message.number("Name").has_value());
CHECK(message.find("Missing") == nullptr);
```
- [ ] **Step 3:** `cmake -B build -G Ninja && cmake --build build` → `message.hpp` olmadığı için derleme hatası.
- [ ] **Step 4:** `Message`'ı uygula. **TEST** → geçer.
- [ ] **Step 5:** `ci.yml`: `ubuntu-24.04` üzerinde `gcc`, `clang` ve `sanitizers` (`-DFLIGHTLOG_SANITIZE=ON`) işleri; yetki `contents: read`.
- [ ] **Step 6:** Commit: `build(repo): CMake iskeletini, CI'ı ve Message tipini ekle`. Projeyi codebase-memory ile indeksle.

### Task 2: FieldDecoder

**Files:** Create `src/dataflash/field_decoder.hpp`, `src/dataflash/field_decoder.cpp`; Test `tests/test_field_decoder.cpp`

**Interfaces — Produces** (`flightlog::dataflash`):
```cpp
std::optional<std::size_t> fieldSize(char typeCode);                    // bilinmeyen karakter: nullopt
FieldValue decodeField(char typeCode, const std::uint8_t* fieldBytes);  // önkoşul: fieldSize(typeCode) dolu
```

- [ ] **Step 1:** Tablo biçiminde başarısız test (karakter, boyut, baytlar, beklenen):

| Tip | Boyut | Baytlar | Beklenen |
|---|---|---|---|
| `b` / `B` | 1 | `FF` | int64 -1 / uint64 255 |
| `M` | 1 | `05` | uint64 5 |
| `h` / `H` | 2 | `FE FF` | int64 -2 / uint64 65534 |
| `i` / `I` | 4 | `FF FF FF FF` | int64 -1 / uint64 4294967295 |
| `q` / `Q` | 8 | 8 × `FF` | int64 -1 / uint64 18446744073709551615 |
| `g` | 2 | `40 4A` | 12.5 |
| `f` | 4 | `00 00 48 41` | 12.5 |
| `d` | 8 | `00 00 00 00 00 00 29 40` | 12.5 |
| `c` / `C` | 2 | `D2 04` | 12.34 |
| `C` | 2 | `FF FF` | 655.35 |
| `e` / `E` | 4 | `FF FF FF FF` | -0.01 / 42949672.95 |
| `L` | 4 | `4C 52 40 1C` | 47.397742 |
| `L` | 4 | `40 80 1A B7` | -122.3 |
| `n` / `N` / `Z` | 4 / 16 / 64 | `47 50 53 00…` | "GPS" |
| `n` | 4 | `41 42 43 44` | "ABCD" (sonlandırıcı yok) |
| `n` | 4 | `FC 00 00 00` | "ü" (Latin-1 → UTF-8) |
| `a` | 64 | `01 00 FF FF 00…` | 32 eleman: 1, -1, 0… |

Ayrıca `fieldSize('x') == nullopt` ve 21 karakterin hepsinin boyutu dolu. Ölçekli sayılar `==` ile karşılaştırılır.
- [ ] **Step 2:** **TEST** → derleme hatası.
- [ ] **Step 3:** Karakter → {boyut, çözücü fonksiyon} tablosuyla uygula; baytları kaydırarak birleştir, ölçekte bölme kullan.
- [ ] **Step 4:** **TEST** → geçer. Commit: `feat(dataflash): 21 alan tipini çözen FieldDecoder'ı ekle`

### Task 3: ByteSource ve ByteCursor

**Files:** Create `include/flightlog/byte_source.hpp`, `src/core/byte_source.cpp`, `src/core/byte_cursor.hpp`, `src/core/byte_cursor.cpp`; Test `tests/test_byte_cursor.cpp`

**Interfaces — Produces:**
```cpp
class ByteSource { public: virtual ~ByteSource() = default;
    virtual std::size_t read(std::uint8_t* destination, std::size_t byteCount) = 0; }; // 0 = veri bitti
class FileByteSource : public ByteSource { public: explicit FileByteSource(const std::string& filePath); }; // açılamazsa std::runtime_error
class MemoryByteSource : public ByteSource { public: explicit MemoryByteSource(std::vector<std::uint8_t> bytes); };
class ByteCursor { public: explicit ByteCursor(std::unique_ptr<ByteSource> source);
    bool ensure(std::size_t byteCount);   // en az bu kadar bayt tamponda mı
    const std::uint8_t* data() const;     // geçerli konum
    void advance(std::size_t byteCount);
    std::size_t available() const; };
```

- [ ] **Step 1:** Başarısız testler: 200 000 baytlık (`i % 251`) kaynak 7'şer ilerlenerek okununca her bayt doğru; her çağrıda en çok 3 bayt veren sahte kaynakla `ensure(10)` true; 5 baytta `ensure(6)` false ve `available() == 5`; olmayan dosya `std::runtime_error`; dizin yolu da `std::runtime_error`.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula (64 KiB tampon; dolunca kalan veri başa taşınır). **TEST** → geçer.
- [ ] **Step 3:** Commit: `feat(core): dosya ve bellek için bayt kaynağı ile imleci ekle`

### Task 4: FormatTable

**Files:** Create `src/dataflash/format_table.hpp`, `src/dataflash/format_table.cpp`; Test `tests/test_format_table.cpp`, `tests/support/log_builder.hpp`

**Interfaces — Produces** (`flightlog::dataflash`):
```cpp
struct FormatEntry { std::size_t bodyLength; std::string typeCodes; std::shared_ptr<const MessageSchema> schema; bool decodable; };
class FormatTable { public: FormatTable();              // FMT (128) kayıtlı başlar
    bool registerFormat(const std::uint8_t* formatBody); // 86 bayt; uzunluk < 3 ise false
    const FormatEntry* find(std::uint8_t typeId) const; };
```
Test yardımcısı `LogBuilder`: `addFormat(typeId, name, typeCodes, columns, totalLength = otomatik)`, `addMessage(typeId, bodyBytes)`,
`addRaw(bytes)`, `build() -> std::vector<std::uint8_t>`.

- [ ] **Step 1:** Başarısız testler: yeni tabloda 128 bulunur, `bodyLength == 86`; MODE `QMBB` → `bodyLength == 11`, alanlar `TimeUS,Mode,ModeNum,Rsn`, `decodable`; toplam uzunluk 2 → `false`; `QMBB` + uzunluk 20 → `decodable == false`; `Qx` → `decodable == false`; 3 tip + 2 alan adı → `decodable == false`; aynı numaraya ikinci kayıt → yenisi geçerli.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula. **TEST** → geçer.
- [ ] **Step 3:** Commit: `feat(dataflash): FMT mesajlarından şema tablosu kur`

### Task 5: LogReader ve DataflashReader

**Files:** Create `include/flightlog/log_reader.hpp`, `include/flightlog/dataflash_reader.hpp`, `src/dataflash/dataflash_reader.cpp`; Test `tests/test_dataflash_reader.cpp`

**Interfaces — Produces:**
```cpp
struct ReadStatistics { std::uint64_t messageCount, skippedBytes, undecodedMessages; bool truncated; };
class LogReader { public: virtual ~LogReader() = default;
    virtual bool next(Message& message) = 0;           // false = log bitti
    virtual ReadStatistics statistics() const = 0; };
std::unique_ptr<LogReader> makeDataflashReader(std::unique_ptr<ByteSource> source);
```
FMT mesajları da `next` ile verilir (pymavlink gibi).

- [ ] **Step 1:** `LogBuilder` ile başarısız testler:
  - FMT + 2 MODE → 3 mesaj; `ModeNum` değerleri doğru; atlanan 0.
  - İki mesaj arasına `00 A3 11 95 FF` → ikinci mesaj okunur, `skippedBytes == 5`.
  - Bilinmeyen tip `A3 95 77` + 4 bayt → `skippedBytes == 7`, sonraki mesaj okunur.
  - Çözülemeyen tip → `undecodedMessages == 1`, sonraki mesaj okunur.
  - Son mesaj yarıda kesik → önceki mesajlar gelir, `truncated`, istisna yok.
  - Son mesajdan sonra `A3 95` → `skippedBytes == 2`, `truncated == false`.
  - Boş kaynak → `false`, `messageCount == 0`, `truncated == false`.
  - 64 KiB rastgele bayt (tohum 1-20) → istisnasız biter.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula. **TEST** → geçer; `-DFLIGHTLOG_SANITIZE=ON` derlemesinde de geçer.
- [ ] **Step 3:** Commit: `feat(dataflash): yeniden senkronize olan akan okuyucuyu ekle`

### Task 6: Komut altyapısı ve `info`

**Files:** Create `include/flightlog/message_consumer.hpp`, `src/core/message_catalog.{hpp,cpp}`, `src/cli/command.hpp`, `src/cli/command_line.{hpp,cpp}`, `src/cli/log_session.{hpp,cpp}`, `src/cli/info_command.{hpp,cpp}`, `src/cli/main.cpp`; Test `tests/test_info_command.cpp`

**Interfaces — Produces:**
```cpp
class MessageConsumer { public: virtual ~MessageConsumer() = default; virtual void onMessage(const Message& message) = 0; };
using LogReaderFactory = std::function<std::unique_ptr<LogReader>(const std::string& filePath)>;
struct CommandStreams { std::ostream& output; std::ostream& error; };
class Command { public: virtual ~Command() = default;
    virtual std::string name() const = 0; virtual std::string usage() const = 0;
    virtual int run(const std::vector<std::string>& arguments, CommandStreams streams) = 0; };
class CommandLine { public: void add(std::unique_ptr<Command> command);
    int run(const std::vector<std::string>& arguments, CommandStreams streams); };
// Logu tüketicilere akıtır; atlanan bayt uyarısını yazar; hiç mesaj yoksa std::runtime_error
void streamLog(LogReader& reader, const std::vector<MessageConsumer*>& consumers, std::ostream& error);
```

- [ ] **Step 1:** Başarısız testler: `info` çıktısında `MODE`, `2` ve `TimeUS,Mode,ModeNum,Rsn` var, tipler ada göre sıralı; bilinmeyen komut ve eksik argüman → 2; `--help` → 0 ve üç komutun kullanımı; `--version` → `flightlog 0.1.0`; boş log ve düz metin dosyası → 1 ve "geçerli DataFlash mesajı bulunamadı"; olmayan dosya → 1.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula; istisnalar yalnızca `CommandLine::run` içinde yakalanır. **TEST** → geçer.
- [ ] **Step 3:** Commit: `feat(cli): komut altyapısını ve info komutunu ekle`

### Task 7: CSV ve `export`

**Files:** Create `src/export/value_formatter.{hpp,cpp}`, `src/export/csv_exporter.{hpp,cpp}`, `src/cli/export_command.{hpp,cpp}`; Modify `src/cli/main.cpp`; Test `tests/test_csv_exporter.cpp`, `tests/test_export_command.cpp`

**Interfaces — Produces:**
```cpp
std::string formatValue(const FieldValue& value);   // double: std::to_chars en kısa tam gösterim; dizi: boşlukla ayrılmış
class CsvExporter : public MessageConsumer { public: CsvExporter(std::string messageName, std::ostream& output);
    void onMessage(const Message& message) override; std::uint64_t rowCount() const; };
```

- [ ] **Step 1:** Başarısız testler: başlık + satırlar; `a,b` → `"a,b"`; `a"b` → `"a""b"`; satır sonu içeren metin tırnaklı; `12.34` → `12.34`; olmayan tip → 1, mesaj tipi adı geçer ve `-o` dosyası oluşmaz; `-o` giriş dosyasıyla aynı (göreli yol ve sembolik bağ dahil) → 1 ve log değişmez; `-o` sonrası değer yok → 2.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula; çıktı dosyası ilk satır gelince açılır, yazma hatası denetlenir. **TEST** → geçer.
- [ ] **Step 3:** Commit: `feat(export): seçilen mesajı CSV'ye döken export komutunu ekle`

### Task 8: SITL logu ve altın test

**Files:** Create `tools/requirements.txt`, `tools/sitl_flight.py`, `tools/make_reference.py`, `data/README.md`, `tests/data/sitl_small.bin`, `tests/data/reference/{GPS,MODE,BAT,BARO,POS,MSG,PARM}.csv`; Test `tests/test_golden.cpp`

**Dışarıdan indirilenler:** `https://firmware.ardupilot.org/Copter/stable/SITL_x86_64_linux_gnu/arducopter` (7,3 MB, resmî ArduPilot sunucusu),
aynı sürümün `copter.parm` dosyası, sanal ortama `pymavlink==2.4.50`. Simülatör ve sanal ortam repoya girmez.

- [ ] **Step 1:** `sitl_flight.py`: simülatörü geçici klasörde başlatır; GUIDED, arm, 30 m kalkış, 50 m kenarlı kare, LOITER, RTL, disarm. Her bekleme zaman aşımlı; simülatör her durumda kapatılır.
- [ ] **Step 2:** Logu üret. 2 MB'ı aşarsa `LOG_BITMASK` daraltılır, `GPS MODE BAT BARO POS ARM MSG` kalır.
- [ ] **Step 3:** `make_reference.py`: `DFReader_binary` ile her tipi CSV'ye yazar (`repr` ile tam sayı gösterimi).
- [ ] **Step 4:** `test_golden.cpp`: 7 tip için başlık aynı, satır sayısı aynı, her hücre sayıysa `double` olarak `==`, değilse metin olarak aynı. Ayrıca `skippedBytes` ve `undecodedMessages` 0.
- [ ] **Step 5:** **TEST** → geçer. Sonra `FieldDecoder`'da `c` ölçeğini geçici olarak 101 yap, altın testin düştüğünü gör, geri al.
- [ ] **Step 6:** Commit: `test(dataflash): çözücüyü SITL logunda pymavlink ile doğrula`

**Yedek kural:** Bu görev geçmeden Aşama B başlamaz. **DUR: Yusuf'un onayı.**

---

# Aşama B: özet ve grafik

### Task 9: SummaryReport ve yazıcılar

**Files:** Create `include/flightlog/summary_report.hpp`, `src/export/text_report_writer.{hpp,cpp}`, `src/export/json_report_writer.{hpp,cpp}`; Test `tests/test_report_writers.cpp`

**Interfaces — Produces:**
```cpp
using ReportScalar = std::variant<std::monostate, double, std::int64_t, std::string>;  // monostate = değer yok
struct ReportField { std::string key; std::string label; std::string unit; ReportScalar value; };
struct ReportTable { std::string key; std::string label; std::vector<std::vector<ReportField>> rows; };
struct SummaryReport { std::vector<ReportField> fields; std::vector<ReportTable> tables; };
class SummaryContributor { public: virtual ~SummaryContributor() = default; virtual void contribute(SummaryReport& report) const = 0; };
class ReportWriter { public: virtual ~ReportWriter() = default; virtual void write(const SummaryReport& report, std::ostream& output) const = 0; };
```

- [ ] **Step 1:** Başarısız testler: JSON `{"max_altitude_m": 30.5, "distance_m": null, "modes": [{"time_s": 1.5, "name": "RTL"}]}` (boşluklar yok sayılır); `"`, `\` ve `\n` kaçışlı; NaN ve sonsuz → `null`; metinde etiket, birim ve yok değer için `-`.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula. **TEST** → geçer. Commit: `feat(export): özet raporu için metin ve JSON yazıcılarını ekle`

### Task 10: Sayısal analizler

**Files:** Create `src/analysis/field_aliases.hpp`, `src/analysis/primary_instance_filter.{hpp,cpp}`, `src/analysis/geo.{hpp,cpp}` ve her biri `.hpp/.cpp` olarak `duration_analyzer`, `altitude_analyzer`, `speed_analyzer`, `distance_analyzer`, `battery_analyzer`, `satellite_analyzer`; Test `tests/test_numeric_analyzers.cpp`

**Interfaces — Produces:**
```cpp
class Analyzer : public MessageConsumer, public SummaryContributor {};   // include/flightlog/analyzer.hpp
double haversineMeters(double latitude1, double longitude1, double latitude2, double longitude2);
class PrimaryInstanceFilter { public: bool accepts(const Message& message); }; // ilk görülen sensöre kilitlenir; alan yoksa true
```
JSON anahtarları: `flight_time_s`, `max_altitude_m` + `altitude_source`, `max_ground_speed_mps`, `distance_m`, `min_battery_v`, `min_satellites`.

- [ ] **Step 1:** Sahte mesajlarla başarısız testler:
  - `haversineMeters(0,0,0,1)` ≈ 111194.9266 (±0.001).
  - Süre: arm 10 s, disarm 70 s, arm 100 s, son mesaj 130 s → 90; `ARM` yok → yok.
  - İrtifa: POS 5, 30.5, 12 ve BARO 99 → 30.5, kaynak `POS`; yalnız BARO → kaynak `BARO`; hep negatif (-3, -1) → -1.
  - Hız: `Status` 1'de 50, `Status` 3'te 4 ve 7 → 7.
  - Mesafe: (47, 8) → (47.001, 8) ≈ 111.195 (±0.001); 0.000001° sapmalı 100 nokta → 0; kilitsiz tek nokta hesaba girmez.
  - Voltaj: 12.6, 0, 11.1 → 11.1. Uydu: kilitsiz 3, kilitli 12 ve 9 → 9.
  - Çift sensör: `I` 0 ve 1 birbirinden 1 km uzakta, ikisi de sabit → mesafe 0; `Inst` 1'in 3.0 V'u yok sayılır.
  - Kilitli GPS hiç yok → hız, mesafe, uydu "yok".
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula. **TEST** → geçer. Commit: `feat(analysis): süre, irtifa, hız, mesafe, batarya ve uydu analizlerini ekle`

### Task 11: Araç, mod ve hata analizleri

**Files:** Create `.hpp/.cpp` olarak `src/analysis/vehicle_detector`, `mode_names`, `vehicle_analyzer`, `mode_analyzer`, `error_analyzer`; Test `tests/test_event_analyzers.cpp`

**Interfaces — Produces:**
```cpp
enum class VehicleType { Unknown, Copter, Plane, Rover };
class VehicleDetector { public: void observe(const Message& message); VehicleType vehicleType() const; };
std::string modeName(VehicleType vehicleType, int modeNumber);   // bilinmiyorsa "MODE_<numara>"
```
Mod tabloları: ArduPilot `ArduCopter/mode.h`, `ArduPlane/mode.h`, `Rover/mode.h` içindeki `Number` enum'ları, adlar aynen.
JSON: `vehicle`, `modes[] {time_s, name}`, `errors[] {time_s, subsystem, code}`.

- [ ] **Step 1:** Başarısız testler: Copter 6 → `RTL`, Plane 11 → `RTL`, Rover 4 → `HOLD`, Copter 8 → `MODE_8`, Unknown 5 → `MODE_5`; MODE mesajı `ArduCopter V4.6.0` metninden önce gelse de ad doğru; iki ERR → iki satır, sırası korunur; ERR yok → boş tablo.
- [ ] **Step 2:** **TEST** → derleme hatası. Uygula; ad çözümü `contribute` içinde yapılır. **TEST** → geçer. Commit: `feat(analysis): araç türü, mod ve hata analizlerini ekle`

### Task 12: `summary` komutu

**Files:** Create `src/analysis/default_analyzers.{hpp,cpp}`, `src/cli/summary_command.{hpp,cpp}`; Modify `src/cli/main.cpp`; Test `tests/test_summary_command.cpp`

**Interfaces — Produces:** `std::vector<std::unique_ptr<Analyzer>> makeDefaultAnalyzers();` (yeni analiz yalnız buraya eklenir)

- [ ] **Step 1:** Başarısız testler, `sitl_small.bin` üzerinde: araç Copter; irtifa 29-33 m; mesafe 200-330 m (kare 200 m + dönüş); mod sırasında GUIDED, LOITER, RTL; süre > 30 s; `--json` çıktısında 10 anahtar da var; GPS'siz sentetik logda `distance_m` `null`; bilinmeyen seçenek → 2.
- [ ] **Step 2:** **TEST** → düşer. Uygula. **TEST** → geçer. Aralık tutmazsa aralığı değil nedeni düzelt.
- [ ] **Step 3:** Commit: `feat(cli): uçuş özeti çıkaran summary komutunu ekle`

### Task 13: Grafikler

**Files:** Create `tools/plot.py`, `docs/images/sitl_flight.png`; Test `tests/test_plot.py` (ctest'e kayıtlı; matplotlib yoksa atlanır)

Kullanım: `tools/plot.py <log.bin> --flightlog build/flightlog -o ucus.png`. `export` ve `summary --json` çıktısını okur; tek PNG'de
irtifa, hız, batarya, GPS rotası. `dataviz` skill'i uygulanır.

- [ ] **Step 1:** Başarısız test: `sitl_small.bin` için çıkış 0 ve PNG imzalı, 10 KB'tan büyük dosya; BAT içermeyen logda da çıkış 0, panelde "veri yok".
- [ ] **Step 2:** Uygula, testi geçir, görüntüyü gözle kontrol et. Commit: `feat(tools): uçuş grafiklerini çizen plot.py'yi ekle`

**DUR: Yusuf'un onayı.**

---

# Aşama C: belgeler ve yayın

### Task 14: Belgeler

**Files:** Create `README.md`, `docs/architecture.md`, `docs/decisions.md`

- [ ] **Step 1:** README sırası: tek cümle + CI rozeti, demo grafiği ve gerçek `summary` çıktısı, neden yaptım, mimari, 10 satırda DataFlash, kurulum ve kullanım, örnek veri, doğrulama, sınırlar ve yol haritası, yapay zekâ notu, MIT. Performans bölümü yalnız ölçüm yapılırsa eklenir.
- [ ] **Step 2:** Yapay zekâ notu: "Tasarım, kod ve testler Claude ile geliştirildi; yönü ve onayları ben verdim. Çözücünün çıktısı pymavlink ile doğrulandı."
- [ ] **Step 3:** README'deki her komutu temiz bir kopyada çalıştır; hepsi yazıldığı gibi çalışır.
- [ ] **Step 4:** `docs/decisions.md`: her karar iki satır (ne, neden). Commit: `docs(repo): README, mimari ve karar belgelerini ekle`

### Task 15: GitHub

- [ ] **Step 1:** Yayın öncesi kontrol: geçmişte e-posta, yol veya anahtar yok; `git log --format=%ae` yalnız GitHub noreply adresini gösterir.
- [ ] **Step 2:** **Yusuf'un onayıyla** herkese açık `YousefHUT/flightlog` reposunu oluştur ve `main`'i gönder.
- [ ] **Step 3:** CI üç işte de yeşil. Sonra **ayrı onayla** `v0.1.0` etiketi ve sürümü. Repoyu profile sabitlemek Yusuf'ta.
