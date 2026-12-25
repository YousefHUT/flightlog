// Tek sayı üreten analizleri sahte mesajlarla sınar.
#include "analysis/altitude_analyzer.hpp"
#include "analysis/battery_analyzer.hpp"
#include "analysis/distance_analyzer.hpp"
#include "analysis/duration_analyzer.hpp"
#include "analysis/geo.hpp"
#include "analysis/satellite_analyzer.hpp"
#include "analysis/speed_analyzer.hpp"

#include "support/message_factory.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>

using Catch::Matchers::WithinAbs;
using namespace flightlog;
using namespace flightlog::testing;

namespace {

// time saniyesinde arm (state 1) veya disarm (state 0) mesajı kurar.
Message makeArm(double time, std::uint64_t state) {
    return makeMessage("ARM", time, {{"ArmState", state}});
}

// instance numaralı bataryanın voltaj mesajını kurar.
Message makeBattery(double voltage, std::uint64_t instance = 0) {
    return makeMessage("BAT", 1.0, {{"Inst", instance}, {"Volt", voltage}});
}

// Kalkış noktasına göre irtifa mesajını kurar.
Message makePosition(double altitude) {
    return makeMessage("POS", 1.0, {{"RelHomeAlt", altitude}});
}

// Barometre irtifası mesajını kurar.
Message makeBarometer(double altitude) {
    return makeMessage("BARO", 1.0, {{"I", std::uint64_t{0}}, {"Alt", altitude}});
}

// Rapordaki key değerini double olarak döndürür; değer yoksa test hata verir.
double numberOf(const SummaryReport& report, const std::string& key) {
    return std::get<double>(valueOf(report, key));
}

}  // namespace

TEST_CASE("haversineMeters ekvatorda bir derecelik yayı doğru ölçer", "[analysis]") {
    CHECK_THAT(haversineMeters(0, 0, 0, 1), WithinAbs(111194.9266, 0.001));
    CHECK(haversineMeters(47, 8, 47, 8) == 0.0);
}

TEST_CASE("Süre, arm aralıklarının toplamıdır", "[analysis]") {
    // İki uçuş; ikincisinde log arm durumunda bitiyor
    const SummaryReport report = analyze<DurationAnalyzer>(
        {makeArm(10, 1), makeArm(70, 0), makeArm(100, 1), makeMessage("ATT", 130, {})});

    CHECK_THAT(numberOf(report, "flight_time_s"), WithinAbs(90.0, 1e-9));
}

TEST_CASE("Süre yinelenen arm mesajında baştan başlamaz", "[analysis]") {
    CHECK_THAT(numberOf(analyze<DurationAnalyzer>({makeArm(10, 1), makeArm(20, 1), makeArm(30, 0), makeArm(40, 0)}),
                        "flight_time_s"),
               WithinAbs(20.0, 1e-9));
}

TEST_CASE("ARM mesajı yoksa süre yoktur", "[analysis]") {
    CHECK(valueOf(analyze<DurationAnalyzer>({makeMessage("ATT", 130, {})}), "flight_time_s") == kMissing);
}

TEST_CASE("İrtifa önce POS'tan, yoksa BARO'dan alınır", "[analysis]") {
    // POS bulunan ve bulunmayan logların raporları
    const SummaryReport withPosition =
        analyze<AltitudeAnalyzer>({makePosition(5), makeBarometer(99), makePosition(30.5), makePosition(12)});
    const SummaryReport barometerOnly = analyze<AltitudeAnalyzer>({makeBarometer(7), makeBarometer(9)});
    const SummaryReport empty = analyze<AltitudeAnalyzer>({});

    CHECK(numberOf(withPosition, "max_altitude_m") == 30.5);
    CHECK(valueOf(withPosition, "altitude_source") == ReportScalar{std::string("POS")});
    CHECK(numberOf(barometerOnly, "max_altitude_m") == 9.0);
    CHECK(valueOf(barometerOnly, "altitude_source") == ReportScalar{std::string("BARO")});
    CHECK(valueOf(empty, "max_altitude_m") == kMissing);
    CHECK(valueOf(empty, "altitude_source") == kMissing);
}

TEST_CASE("İrtifa hep negatifse en büyüğü verilir, NaN yok sayılır", "[analysis]") {
    CHECK(numberOf(analyze<AltitudeAnalyzer>(
                       {makePosition(-3), makePosition(std::numeric_limits<double>::quiet_NaN()), makePosition(-1)}),
                   "max_altitude_m") == -1.0);
}

TEST_CASE("Hız yalnızca 3B kilit varken sayılır", "[analysis]") {
    CHECK(numberOf(analyze<SpeedAnalyzer>({makeGps(1, 0, 0, 50), makeGps(3, 0, 0, 4), makeGps(3, 0, 0, 7)}),
                   "max_ground_speed_mps") == 7.0);
}

TEST_CASE("Mesafe kilitli noktalar arasında birikir", "[analysis]") {
    // Kilitsiz (0, 0) noktası hesaba girerse mesafe binlerce kilometre çıkar
    const SummaryReport report =
        analyze<DistanceAnalyzer>({makeGps(1, 0, 0), makeGps(3, 47, 8), makeGps(1, 0, 0), makeGps(4, 47.001, 8)});

    CHECK_THAT(numberOf(report, "distance_m"), WithinAbs(111.195, 0.001));
}

TEST_CASE("Mesafe duran araçtaki GPS gürültüsünü saymaz", "[analysis]") {
    // 0.1 m ileri geri oynayan noktalar
    std::vector<Message> messages;
    // index: noktanın sırası
    for (int index = 0; index < 100; ++index) {
        messages.push_back(makeGps(3, index % 2 == 0 ? 47.0 : 47.000001, 8));
    }

    CHECK(numberOf(analyze<DistanceAnalyzer>(messages), "distance_m") == 0.0);
}

TEST_CASE("Mesafe yavaş hareketi kaybetmez", "[analysis]") {
    // Her adımda 0.111 m ilerleyen 1001 nokta: toplam 111.195 m
    std::vector<Message> messages;
    // index: noktanın sırası
    for (int index = 0; index <= 1000; ++index) {
        messages.push_back(makeGps(3, 47.0 + index * 1e-6, 8));
    }

    CHECK_THAT(numberOf(analyze<DistanceAnalyzer>(messages), "distance_m"), WithinAbs(111.195, 1.0));
}

TEST_CASE("Voltajın sıfır okumaları yok sayılır", "[analysis]") {
    CHECK(numberOf(analyze<BatteryAnalyzer>({makeBattery(12.6), makeBattery(0), makeBattery(11.1)}),
                   "min_battery_v") == 11.1);
    CHECK(valueOf(analyze<BatteryAnalyzer>({makeBattery(0)}), "min_battery_v") == kMissing);
}

TEST_CASE("Uydu sayısının en düşüğü 3B kilit varken alınır", "[analysis]") {
    CHECK(valueOf(analyze<SatelliteAnalyzer>(
                      {makeGps(1, 0, 0, 0, 3), makeGps(3, 0, 0, 0, 12), makeGps(3, 0, 0, 0, 9)}),
                  "min_satellites") == ReportScalar{std::int64_t{9}});
}

TEST_CASE("Çift sensörlü logda yalnızca ilk görülen kullanılır", "[analysis]") {
    // Birbirinden yaklaşık 1 km uzaktaki, ikisi de sabit iki GPS
    std::vector<Message> messages;
    // round: iki GPS'in birer mesaj verdiği tur
    for (int round = 0; round < 5; ++round) {
        messages.push_back(makeGps(3, 47.0, 8, 1, 10, 0));
        messages.push_back(makeGps(3, 47.01, 8, 9, 4, 1));
    }

    CHECK(numberOf(analyze<DistanceAnalyzer>(messages), "distance_m") == 0.0);
    CHECK(numberOf(analyze<SpeedAnalyzer>(messages), "max_ground_speed_mps") == 1.0);
    CHECK(valueOf(analyze<SatelliteAnalyzer>(messages), "min_satellites") == ReportScalar{std::int64_t{10}});
    CHECK(numberOf(analyze<BatteryAnalyzer>({makeBattery(12, 0), makeBattery(3, 1)}), "min_battery_v") == 12.0);
}

TEST_CASE("GPS kilidi hiç olmayan logda GPS değerleri sıfır değil, yoktur", "[analysis]") {
    // Kapalı alanda alınmış GPS mesajları
    const std::vector<Message> messages = {makeGps(0, 0, 0, 0, 0), makeGps(1, 0, 0, 0, 2)};

    CHECK(valueOf(analyze<SpeedAnalyzer>(messages), "max_ground_speed_mps") == kMissing);
    CHECK(valueOf(analyze<DistanceAnalyzer>(messages), "distance_m") == kMissing);
    CHECK(valueOf(analyze<SatelliteAnalyzer>(messages), "min_satellites") == kMissing);
}

TEST_CASE("Eski CURR mesajındaki voltaj okunur", "[analysis]") {
    // Copter 3.5 voltajı volt olarak, daha eskiler tam sayı santivolt olarak yazar
    CHECK(numberOf(analyze<BatteryAnalyzer>({makeMessage("CURR", 1, {{"Volt", 12.29}})}), "min_battery_v") == 12.29);
    CHECK(numberOf(analyze<BatteryAnalyzer>({makeMessage("CURR", 1, {{"Volt", std::int64_t{1172}}})}),
                   "min_battery_v") == 11.72);
}
