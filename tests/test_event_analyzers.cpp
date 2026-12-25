// Araç türü, mod değişimi ve hata analizlerini sınar.
#include "analysis/error_analyzer.hpp"
#include "analysis/mode_analyzer.hpp"
#include "analysis/mode_names.hpp"
#include "analysis/vehicle_analyzer.hpp"

#include "support/message_factory.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace flightlog;
using namespace flightlog::testing;

namespace {

// text metnini taşıyan MSG mesajı kurar.
Message makeText(const std::string& text) {
    return makeMessage("MSG", 1.0, {{"Message", text}});
}

// time saniyesinde modeNumber moduna geçiş mesajı kurar.
Message makeMode(double time, std::uint64_t modeNumber) {
    return makeMessage("MODE", time, {{"Mode", modeNumber}, {"ModeNum", modeNumber}});
}

// Tablonun row satırındaki column hücresinin değerini döndürür.
ReportScalar cellOf(const ReportTable& table, std::size_t row, std::size_t column) {
    return table.rows.at(row).at(column).value;
}

}  // namespace

TEST_CASE("Mod adı araç türüne göre değişir", "[analysis][mode]") {
    CHECK(modeName(VehicleType::Copter, 6) == "RTL");
    CHECK(modeName(VehicleType::Copter, 0) == "STABILIZE");
    CHECK(modeName(VehicleType::Copter, 28) == "TURTLE");
    CHECK(modeName(VehicleType::Plane, 11) == "RTL");
    CHECK(modeName(VehicleType::Plane, 5) == "FLY_BY_WIRE_A");
    CHECK(modeName(VehicleType::Rover, 4) == "HOLD");
}

TEST_CASE("Bilinmeyen mod numarasıyla gösterilir", "[analysis][mode]") {
    CHECK(modeName(VehicleType::Copter, 8) == "MODE_8");
    CHECK(modeName(VehicleType::Unknown, 5) == "MODE_5");
}

TEST_CASE("Araç türü açılış metninden bulunur", "[analysis][vehicle]") {
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("ArduCopter V4.7.3 (d9c5097c)")}), "vehicle") ==
          ReportScalar{std::string("Copter")});
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("ArduPlane V4.6.0")}), "vehicle") ==
          ReportScalar{std::string("Plane")});
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("ArduRover V4.6.0")}), "vehicle") ==
          ReportScalar{std::string("Rover")});
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("Rover V4.0.0")}), "vehicle") ==
          ReportScalar{std::string("Rover")});
}

TEST_CASE("Araç türü rastgele metinden uydurulmaz", "[analysis][vehicle]") {
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("New mission"), makeText("Follow ArduPlane target")}),
                  "vehicle") == kMissing);
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("ArduCopter V4.7.3"), makeText("ArduPlane V4.6.0")}),
                  "vehicle") == ReportScalar{std::string("Copter")});
}

TEST_CASE("Mod değişimleri zamanı ve adıyla sıralanır", "[analysis][mode]") {
    // Araç türü ilk mod mesajından sonra öğreniliyor
    const SummaryReport report =
        analyze<ModeAnalyzer>({makeMode(1.5, 4), makeText("ArduCopter V4.7.3"), makeMode(20, 6)});

    REQUIRE(report.tables.size() == 1);
    CHECK(report.tables[0].key == "modes");
    REQUIRE(report.tables[0].rows.size() == 2);
    CHECK(report.tables[0].rows[0][0].key == "time_s");
    CHECK(cellOf(report.tables[0], 0, 0) == ReportScalar{1.5});
    CHECK(cellOf(report.tables[0], 0, 1) == ReportScalar{std::string("GUIDED")});
    CHECK(cellOf(report.tables[0], 1, 1) == ReportScalar{std::string("RTL")});
}

TEST_CASE("Aynı modun yinelenen kaydı değişim sayılmaz", "[analysis][mode]") {
    // ArduCopter her arm'da geçerli modu yeniden yazar
    const SummaryReport report = analyze<ModeAnalyzer>({makeMode(4, 4), makeMode(44, 4), makeMode(99, 6), makeMode(120, 4)});

    REQUIRE(report.tables[0].rows.size() == 3);
    CHECK(cellOf(report.tables[0], 0, 0) == ReportScalar{4.0});
    CHECK(cellOf(report.tables[0], 1, 0) == ReportScalar{99.0});
    CHECK(cellOf(report.tables[0], 2, 0) == ReportScalar{120.0});
}

TEST_CASE("Hatalar log sırasıyla listelenir", "[analysis][error]") {
    // Pil hatası ve düzelmesi
    const SummaryReport report =
        analyze<ErrorAnalyzer>({makeMessage("ERR", 12, {{"Subsys", std::uint64_t{6}}, {"ECode", std::uint64_t{1}}}),
                                makeMessage("ERR", 15, {{"Subsys", std::uint64_t{6}}, {"ECode", std::uint64_t{0}}})});

    REQUIRE(report.tables.size() == 1);
    CHECK(report.tables[0].key == "errors");
    REQUIRE(report.tables[0].rows.size() == 2);
    CHECK(cellOf(report.tables[0], 0, 0) == ReportScalar{12.0});
    CHECK(cellOf(report.tables[0], 0, 1) == ReportScalar{std::int64_t{6}});
    CHECK(cellOf(report.tables[0], 0, 2) == ReportScalar{std::int64_t{1}});
    CHECK(cellOf(report.tables[0], 1, 2) == ReportScalar{std::int64_t{0}});
}

TEST_CASE("Hata yoksa tablo boş ama vardır", "[analysis][error]") {
    // Hatasız logun raporu
    const SummaryReport report = analyze<ErrorAnalyzer>({});

    REQUIRE(report.tables.size() == 1);
    CHECK(report.tables[0].rows.empty());
}

TEST_CASE("Eski ArduCopter açılış metni tanınır", "[analysis][vehicle]") {
    CHECK(valueOf(analyze<VehicleAnalyzer>({makeText("APM:Copter V3.5.5 (27229c83)")}), "vehicle") ==
          ReportScalar{std::string("Copter")});
}

TEST_CASE("Açılış metni yoksa araç türü SYSID_SW_TYPE parametresinden bulunur", "[analysis][vehicle]") {
    // value değerli SYSID_SW_TYPE parametresinden bulunan aracı döndürür
    const auto vehicleOf = [](double value) {
        return valueOf(analyze<VehicleAnalyzer>({makeMessage(
                           "PARM", 1, {{"Name", std::string("SYSID_SW_TYPE")}, {"Value", value}})}),
                       "vehicle");
    };

    CHECK(vehicleOf(0) == ReportScalar{std::string("Plane")});
    CHECK(vehicleOf(10) == ReportScalar{std::string("Copter")});
    CHECK(vehicleOf(20) == ReportScalar{std::string("Rover")});
    CHECK(vehicleOf(40) == kMissing);
}

TEST_CASE("Eski logların milisaniye zamanı saniyeye çevrilir", "[analysis][mode]") {
    // Mikrosaniye alanı olmayan eski MODE mesajı
    const Message message(std::make_shared<const MessageSchema>(MessageSchema{"MODE", {"TimeMS", "Mode", "ModeNum"}}),
                          {std::uint64_t{3369222}, std::uint64_t{8}, std::uint64_t{8}});

    CHECK(cellOf(analyze<ModeAnalyzer>({message}).tables[0], 0, 0) == ReportScalar{3369.222});
}
