// Komut satırının genel davranışını ve info komutunu sınar.
#include "support/command_runner.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using Catch::Matchers::ContainsSubstring;
using flightlog::testing::Bytes;
using flightlog::testing::CommandResult;
using flightlog::testing::runFlightlog;
using flightlog::testing::sampleLog;
using flightlog::testing::TemporaryDirectory;

TEST_CASE("info mesaj tiplerini adet ve alanlarıyla, ada göre sıralı listeler", "[cli][info]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("info_lists");
    // Komutun sonucu
    const CommandResult result = runFlightlog({"info", directory.write("log.bin", sampleLog())});

    CHECK(result.exitCode == 0);
    CHECK(result.error.empty());
    CHECK_THAT(result.output, ContainsSubstring("TimeUS,Mode,ModeNum,Rsn"));
    CHECK_THAT(result.output, ContainsSubstring("TimeUS,Inst,Volt"));
    CHECK_THAT(result.output, ContainsSubstring("Toplam: 6 mesaj, 3 tip"));
    CHECK(result.output.find("BAT ") < result.output.find("FMT "));
    CHECK(result.output.find("FMT ") < result.output.find("MODE "));
}

TEST_CASE("info bozuk logda sonucu gösterir ve uyarır", "[cli][info]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("info_warns");
    // İlk FMT mesajından (89 bayt) sonra 4 çöp bayt eklenmiş log
    Bytes bytes = sampleLog();
    bytes.insert(bytes.begin() + 89, {1, 2, 3, 4});
    // Komutun sonucu
    const CommandResult result = runFlightlog({"info", directory.write("log.bin", bytes)});

    CHECK(result.exitCode == 0);
    CHECK_THAT(result.output, ContainsSubstring("Toplam: 6 mesaj"));
    CHECK_THAT(result.error, ContainsSubstring("uyarı: 4 bayt atlandı"));
}

TEST_CASE("info yarım kalmış logu bildirir", "[cli][info]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("info_truncated");
    // Son mesajı kesilmiş log
    Bytes bytes = sampleLog();
    bytes.pop_back();
    // Komutun sonucu
    const CommandResult result = runFlightlog({"info", directory.write("log.bin", bytes)});

    CHECK(result.exitCode == 0);
    CHECK_THAT(result.error, ContainsSubstring("uyarı: log bir mesajın ortasında bitiyor"));
}

TEST_CASE("DataFlash olmayan veya boş dosya açık bir hatayla reddedilir", "[cli]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("not_dataflash");
    // Düz metin dosyasının baytları
    const std::string plainText = "bu bir uçuş logu değil\n";

    // logPath: mesaj içermeyen dosyalardan biri
    for (const std::string& logPath :
         {directory.write("empty.bin", {}), directory.write("text.txt", Bytes(plainText.begin(), plainText.end()))}) {
        CAPTURE(logPath);
        // Komutun sonucu
        const CommandResult result = runFlightlog({"info", logPath});
        CHECK(result.exitCode == 1);
        CHECK(result.output.empty());
        CHECK_THAT(result.error, ContainsSubstring("geçerli DataFlash mesajı bulunamadı"));
    }
}

TEST_CASE("Olmayan dosya çalışma hatasıdır", "[cli]") {
    // Komutun sonucu
    const CommandResult result = runFlightlog({"info", "/olmayan/log.bin"});

    CHECK(result.exitCode == 1);
    CHECK_THAT(result.error, ContainsSubstring("dosya açılamadı: /olmayan/log.bin"));
}

TEST_CASE("Yanlış kullanım 2 ile biter ve kullanımı gösterir", "[cli]") {
    // Hiç argüman, bilinmeyen komut, eksik ve fazla argüman
    const std::vector<std::vector<std::string>> invalidArguments = {{}, {"fly"}, {"info"}, {"info", "a", "b"}, {"info", "--x"}};
    // arguments: hatalı argüman listelerinden biri
    for (const std::vector<std::string>& arguments : invalidArguments) {
        CAPTURE(arguments);
        // Komutun sonucu
        const CommandResult result = runFlightlog(arguments);
        CHECK(result.exitCode == 2);
        CHECK_THAT(result.error, ContainsSubstring("flightlog info <log>"));
    }
}

TEST_CASE("--help ve --version bilgi verip başarıyla biter", "[cli]") {
    // Yardım ve sürüm çıktıları
    const CommandResult help = runFlightlog({"--help"});
    const CommandResult version = runFlightlog({"--version"});

    CHECK(help.exitCode == 0);
    CHECK_THAT(help.output, ContainsSubstring("flightlog info <log>"));
    CHECK(version.exitCode == 0);
    CHECK(version.output == "flightlog 0.1.0\n");
}

TEST_CASE("Standart çıktıya yazılamazsa her komut hata verir", "[cli]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("output_failure");
    // Örnek log
    const std::string logPath = directory.write("log.bin", sampleLog());
    // Denenen komutlar
    const std::vector<std::vector<std::string>> commands = {{"info", logPath}, {"summary", logPath}, {"export", logPath, "BAT"}};
    // arguments: denenen komutlardan biri
    for (const std::vector<std::string>& arguments : commands) {
        CAPTURE(arguments);
        // Dolu disk gibi her yazmayı reddeden çıktı
        std::ostringstream output;
        output.setstate(std::ios::badbit);
        std::ostringstream error;
        CHECK(flightlog::cli::runApplication(arguments, {output, error}) == 1);
        CHECK_THAT(error.str(), ContainsSubstring("çıktı yazılamadı"));
    }
}

TEST_CASE("info mesaj adındaki terminal komutlarını etkisizleştirir", "[cli][info]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("info_escape");
    // Adı ekranı temizleyen kaçış kodu olan mesaj tipi içeren log
    const Bytes bytes = flightlog::testing::LogBuilder()
                            .addFormat(150, "\x1b[2J", "B", "A\x07", 4)
                            .addMessage(150, {1})
                            .build();
    // Komutun sonucu
    const CommandResult result = runFlightlog({"info", directory.write("log.bin", bytes)});

    CHECK(result.exitCode == 0);
    CHECK(result.output.find('\x1b') == std::string::npos);
    CHECK(result.output.find('\x07') == std::string::npos);
    CHECK_THAT(result.output, ContainsSubstring("?[2J"));
}
