// export komutunu dosya ve standart çıktı ile sınar.
#include "support/command_runner.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>

using Catch::Matchers::ContainsSubstring;
using flightlog::testing::CommandResult;
using flightlog::testing::readFile;
using flightlog::testing::runFlightlog;
using flightlog::testing::sampleLog;
using flightlog::testing::TemporaryDirectory;

namespace {

// sampleLog() içindeki BAT mesajlarının beklenen CSV'si
const std::string kExpectedBatteryCsv = "TimeUS,Inst,Volt\n1500,0,12.34\n2500,0,12\n";

}  // namespace

TEST_CASE("export -o verilmezse standart çıktıya yazar", "[cli][export]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("export_stdout");
    // Komutun sonucu
    const CommandResult result = runFlightlog({"export", directory.write("log.bin", sampleLog()), "BAT"});

    CHECK(result.exitCode == 0);
    CHECK(result.output == kExpectedBatteryCsv);
}

TEST_CASE("export -o ile dosyaya yazar", "[cli][export]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("export_file");
    // Oluşması beklenen dosya
    const std::string csvPath = directory.file("bat.csv");
    // Komutun sonucu
    const CommandResult result =
        runFlightlog({"export", directory.write("log.bin", sampleLog()), "BAT", "-o", csvPath});

    CHECK(result.exitCode == 0);
    CHECK(result.output.empty());
    CHECK(readFile(csvPath) == kExpectedBatteryCsv);
}

TEST_CASE("export logda olmayan tipte dosya oluşturmaz", "[cli][export]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("export_missing");
    // Oluşmaması gereken dosya
    const std::string csvPath = directory.file("gps.csv");
    // Komutun sonucu
    const CommandResult result =
        runFlightlog({"export", directory.write("log.bin", sampleLog()), "GPS", "-o", csvPath});

    CHECK(result.exitCode == 1);
    CHECK_THAT(result.error, ContainsSubstring("logda GPS mesajı yok"));
    CHECK_FALSE(std::filesystem::exists(csvPath));
}

TEST_CASE("export log dosyasının üzerine yazmaz", "[cli][export]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("export_overwrite");
    // Korunması gereken log
    const std::string logPath = directory.write("log.bin", sampleLog());
    // Aynı dosyayı gösteren sembolik bağ
    const std::string linkPath = directory.file("link.csv");
    std::filesystem::create_symlink(logPath, linkPath);
    // Logun ilk hali
    const std::string originalContent = readFile(logPath);

    // outputPath: logu gösteren farklı yazımlardan biri
    for (const std::string& outputPath : {logPath, linkPath, directory.file("./log.bin")}) {
        CAPTURE(outputPath);
        // Komutun sonucu
        const CommandResult result = runFlightlog({"export", logPath, "BAT", "-o", outputPath});
        CHECK(result.exitCode == 1);
        CHECK_THAT(result.error, ContainsSubstring("çıktı, log dosyasının kendisi olamaz"));
        CHECK(readFile(logPath) == originalContent);
    }
}

TEST_CASE("export yazamadığı çıktıyı hata olarak bildirir", "[cli][export]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("export_unwritable");
    // Örnek log
    const std::string logPath = directory.write("log.bin", sampleLog());

    CHECK(runFlightlog({"export", logPath, "BAT", "-o", directory.file("yok/bat.csv")}).exitCode == 1);
    if (std::filesystem::exists("/dev/full")) {
        // Dolu diske yazmanın sonucu
        const CommandResult result = runFlightlog({"export", logPath, "BAT", "-o", "/dev/full"});
        CHECK(result.exitCode == 1);
        CHECK_THAT(result.error, ContainsSubstring("yazılamadı"));
    }
}

TEST_CASE("export eksik veya bilinmeyen argümanda kullanım hatası verir", "[cli][export]") {
    CHECK(runFlightlog({"export", "log.bin"}).exitCode == 2);
    CHECK(runFlightlog({"export", "log.bin", "GPS", "-o"}).exitCode == 2);
    CHECK(runFlightlog({"export", "log.bin", "GPS", "--yok"}).exitCode == 2);
    CHECK(runFlightlog({"export", "log.bin", "GPS", "BAT"}).exitCode == 2);
}
