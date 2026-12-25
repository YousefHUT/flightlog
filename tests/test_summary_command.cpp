// summary komutunu, rotası bilinen gerçek SITL loguyla ve eksik verili loglarla sınar.
#include "support/command_runner.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <cstdlib>
#include <stdexcept>

using Catch::Matchers::ContainsSubstring;
using flightlog::testing::CommandResult;
using flightlog::testing::runFlightlog;
using flightlog::testing::sampleLog;
using flightlog::testing::TemporaryDirectory;

namespace {

// Rotası bilinen SITL logu: 30 m kalkış, 50 m kenarlı kare, LOITER, RTL
const std::string kLogPath = std::string(FLIGHTLOG_TEST_DATA_DIR) + "/sitl_small.bin";

// JSON metnindeki key anahtarının sayı değerini döndürür.
double jsonNumber(const std::string& json, const std::string& key) {
    // Anahtarın JSON'daki yazımı
    const std::string marker = "\"" + key + "\": ";
    // Anahtarın konumu
    const std::size_t position = json.find(marker);
    if (position == std::string::npos) {
        throw std::out_of_range("JSON'da yok: " + key);
    }
    return std::strtod(json.c_str() + position + marker.size(), nullptr);
}

}  // namespace

TEST_CASE("summary SITL uçuşunun bilinen değerlerini bulur", "[cli][summary]") {
    // Komutun sonucu
    const CommandResult result = runFlightlog({"summary", kLogPath, "--json"});

    REQUIRE(result.exitCode == 0);
    CHECK(result.error.empty());
    CHECK_THAT(result.output, ContainsSubstring("\"vehicle\": \"Copter\""));
    CHECK_THAT(result.output, ContainsSubstring("\"altitude_source\": \"POS\""));
    // Betik 30 m'ye kalktı
    CHECK(jsonNumber(result.output, "max_altitude_m") > 29.0);
    CHECK(jsonNumber(result.output, "max_altitude_m") < 33.0);
    // Karenin çevresi 200 m; köşe dönüşleri ve kalkış/iniş kayması payı eklenir
    CHECK(jsonNumber(result.output, "distance_m") > 200.0);
    CHECK(jsonNumber(result.output, "distance_m") < 330.0);
    // Logda ArmState=1 mesajı yok (ArduPilot'un varsayılanı); süre yine de bulunmalı. Arm 42,49 s, disarm 145,71 s
    CHECK(jsonNumber(result.output, "flight_time_s") > 103.0);
    CHECK(jsonNumber(result.output, "flight_time_s") < 103.5);
    CHECK(jsonNumber(result.output, "max_ground_speed_mps") > 1.0);
    CHECK(jsonNumber(result.output, "max_ground_speed_mps") < 20.0);
    CHECK(jsonNumber(result.output, "min_battery_v") > 9.0);
    CHECK(jsonNumber(result.output, "min_battery_v") < 12.7);
    CHECK(jsonNumber(result.output, "min_satellites") == 10.0);
    CHECK_THAT(result.output, ContainsSubstring("\"errors\": []"));
}

TEST_CASE("summary mod değişimlerini uçuş sırasıyla verir", "[cli][summary]") {
    // JSON çıktısı
    const std::string json = runFlightlog({"summary", "--json", kLogPath}).output;
    // Rotadaki modların konumları
    const std::size_t guidedPosition = json.find("\"GUIDED\"");
    const std::size_t loiterPosition = json.find("\"LOITER\"");
    const std::size_t rtlPosition = json.find("\"RTL\"");

    REQUIRE(rtlPosition != std::string::npos);
    CHECK(guidedPosition < loiterPosition);
    CHECK(loiterPosition < rtlPosition);
}

TEST_CASE("summary varsayılan olarak okunur metin yazar", "[cli][summary]") {
    // Komutun sonucu
    const CommandResult result = runFlightlog({"summary", kLogPath});

    CHECK(result.exitCode == 0);
    CHECK_THAT(result.output, ContainsSubstring("Araç"));
    CHECK_THAT(result.output, ContainsSubstring("Mod değişimleri\n"));
    CHECK_THAT(result.output, ContainsSubstring("Hatalar\n  yok\n"));
}

TEST_CASE("summary logda olmayan değerleri uydurmaz", "[cli][summary]") {
    // Testin geçici klasörü
    const TemporaryDirectory directory("summary_missing");
    // GPS, irtifa ve ARM içermeyen log
    const std::string logPath = directory.write("log.bin", sampleLog());
    // JSON çıktısı
    const std::string json = runFlightlog({"summary", logPath, "--json"}).output;

    // key: logda karşılığı olmayan değerlerden biri
    for (const std::string key :
         {"vehicle", "flight_time_s", "max_altitude_m", "altitude_source", "max_ground_speed_mps", "distance_m", "min_satellites"}) {
        CAPTURE(key);
        CHECK_THAT(json, ContainsSubstring("\"" + key + "\": null"));
    }
    CHECK(jsonNumber(json, "min_battery_v") == 12.0);
    CHECK_THAT(json, ContainsSubstring("\"MODE_4\""));
}

TEST_CASE("summary yanlış argümanda kullanım hatası verir", "[cli][summary]") {
    CHECK(runFlightlog({"summary"}).exitCode == 2);
    CHECK(runFlightlog({"summary", kLogPath, "--xml"}).exitCode == 2);
    CHECK(runFlightlog({"summary", kLogPath, kLogPath}).exitCode == 2);
}
