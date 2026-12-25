// Uçuşun ne zaman başlayıp bittiğinin bulunmasını, ArduPilot'un gerçek kayıt alışkanlıklarıyla sınar.
#include "analysis/battery_analyzer.hpp"
#include "analysis/default_analyzers.hpp"
#include "analysis/duration_analyzer.hpp"
#include "analysis/flight_only_analyzer.hpp"
#include "analysis/speed_analyzer.hpp"

#include "support/message_factory.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;
using namespace flightlog;
using namespace flightlog::testing;

namespace {

// time saniyesinde arm (state 1) veya disarm (state 0) mesajı kurar.
Message makeArm(double time, std::uint64_t state) {
    return makeMessage("ARM", time, {{"ArmState", state}});
}

// time saniyesinde eventId numaralı olay mesajı kurar; 10 arm, 11 disarm demektir.
Message makeEvent(double time, std::uint64_t eventId) {
    return makeMessage("EV", time, {{"Id", eventId}});
}

// messages'a first ile last saniyeleri arasında saniyede bir sıradan mesaj ekler.
void addActivity(std::vector<Message>& messages, int first, int last) {
    // second: eklenen mesajın zamanı
    for (int second = first; second <= last; ++second) {
        messages.push_back(makeMessage("ATT", second, {}));
    }
}

// messages'tan hesaplanan uçuş süresi değerini döndürür.
ReportScalar flightTime(const std::vector<Message>& messages) {
    return valueOf(analyze<DurationAnalyzer>(messages), "flight_time_s");
}

// messages'tan uçuş dışı süreyi atarak hesaplanan en yüksek hız değerini döndürür.
ReportScalar flightSpeed(const std::vector<Message>& messages) {
    // Yalnızca uçuşu gören hız analizi
    FlightOnlyAnalyzer analyzer([] { return std::make_unique<SpeedAnalyzer>(); });
    // message: verilen mesajlardan biri
    for (const Message& message : messages) {
        analyzer.onMessage(message);
    }
    // Analizin raporu
    SummaryReport report;
    analyzer.contribute(report);
    return valueOf(report, "max_ground_speed_mps");
}

}  // namespace

TEST_CASE("Arm mesajı kaydedilmemiş ilk uçuş logun başından sayılır", "[flight_phase]") {
    // LOG_DISARMED=0 iken log arm ile açılır ve ArmState=1 mesajı kaybolur
    std::vector<Message> messages;
    addActivity(messages, 40, 100);
    messages.push_back(makeArm(100, 0));

    CHECK(flightTime(messages) == ReportScalar{60.0});
}

TEST_CASE("Reddedilen arm denemesinin kaydı uçuşa katılmaz", "[flight_phase]") {
    // Reddedilen deneme 5-18 s arasını kaydettirir, uçuş 72. saniyede başlar
    std::vector<Message> messages;
    addActivity(messages, 5, 18);
    addActivity(messages, 72, 100);
    messages.push_back(makeArm(100, 0));

    CHECK(flightTime(messages) == ReportScalar{28.0});
}

TEST_CASE("İlk arm mesajı kayıpken sonraki uçuşlar da eklenir", "[flight_phase]") {
    // İki uçuş: 40-100 s ve 200-260 s
    std::vector<Message> messages;
    addActivity(messages, 40, 100);
    messages.push_back(makeArm(100, 0));
    messages.push_back(makeArm(200, 1));
    messages.push_back(makeArm(260, 0));

    CHECK(flightTime(messages) == ReportScalar{120.0});
}

TEST_CASE("ARM mesajı olmayan eski sürümlerde EV olayları kullanılır", "[flight_phase]") {
    CHECK(flightTime({makeEvent(10, 10), makeEvent(30, 28), makeEvent(70, 11)}) == ReportScalar{60.0});
}

TEST_CASE("Aynı anı bildiren ARM ve EV süreyi iki kez saymaz", "[flight_phase]") {
    CHECK(flightTime({makeArm(10, 1), makeEvent(10, 10), makeArm(70, 0), makeEvent(70, 11)}) == ReportScalar{60.0});
}

TEST_CASE("Yerdeki değerler uçuş özetine girmez", "[flight_phase]") {
    CHECK(flightSpeed({makeGps(3, 0, 0, 50), makeArm(1, 1), makeGps(3, 0, 0, 7), makeArm(1, 0), makeGps(3, 0, 0, 40)}) ==
          ReportScalar{7.0});
}

TEST_CASE("Arm mesajı kayıpsa ilk disarm'a kadarki değerler uçuştur", "[flight_phase]") {
    CHECK(flightSpeed({makeGps(3, 0, 0, 7), makeArm(1, 0), makeGps(3, 0, 0, 40)}) == ReportScalar{7.0});
}

TEST_CASE("Arm bilgisi hiç yoksa logun tamamı kullanılır", "[flight_phase]") {
    CHECK(flightSpeed({makeGps(3, 0, 0, 7), makeGps(3, 0, 0, 40)}) == ReportScalar{40.0});
}

TEST_CASE("Özet, batarya takılmadan önceki voltajı uçuşa katmaz", "[flight_phase]") {
    // USB ile açılmış araç: önce 0.03 V gürültü, sonra uçuşta 15.9 V
    const std::vector<Message> messages = {
        makeMessage("BAT", 1, {{"Inst", std::uint64_t{0}}, {"Volt", 0.03}}), makeArm(10, 1),
        makeMessage("BAT", 11, {{"Inst", std::uint64_t{0}}, {"Volt", 15.9}}), makeArm(20, 0)};
    // Özette çalışan bütün analizlerin raporu
    SummaryReport report;
    // analyzer: sıradaki analiz
    for (const std::unique_ptr<Analyzer>& analyzer : makeDefaultAnalyzers()) {
        // message: verilen mesajlardan biri
        for (const Message& message : messages) {
            analyzer->onMessage(message);
        }
        analyzer->contribute(report);
    }

    CHECK(valueOf(report, "min_battery_v") == ReportScalar{15.9});
}

TEST_CASE("Çalışmayan ilk sensör sağlam ikinciyi gizlemez", "[flight_phase]") {
    CHECK(valueOf(analyze<SpeedAnalyzer>({makeGps(1, 0, 0, 0, 0, 0), makeGps(3, 0, 0, 7, 12, 1)}),
                  "max_ground_speed_mps") == ReportScalar{7.0});
    CHECK(valueOf(analyze<BatteryAnalyzer>({makeMessage("BAT", 1, {{"Inst", std::uint64_t{0}}, {"Volt", 0.0}}),
                                            makeMessage("BAT", 1, {{"Inst", std::uint64_t{1}}, {"Volt", 15.5}})}),
                  "min_battery_v") == ReportScalar{15.5});
}

TEST_CASE("Eski GPS mesajındaki GPS saati log saatiyle karıştırılmaz", "[flight_phase]") {
    // TimeMS GPS haftasının saati (8697 s), T ise aracın saatidir (20 s)
    const Message gps(std::make_shared<const MessageSchema>(MessageSchema{"GPS", {"Status", "TimeMS", "Week", "T"}}),
                      {std::uint64_t{3}, std::uint64_t{8697800}, std::uint64_t{1792}, std::uint64_t{20000}});

    // Log arm durumunda biter; GPS saati kullanılsaydı süre binlerce saniye çıkardı
    CHECK(flightTime({makeArm(10, 1), gps}) == ReportScalar{10.0});
}
