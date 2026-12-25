// Özet raporunun metin ve JSON biçimlerini sınar.
#include "export/json_report_writer.hpp"
#include "export/text_report_writer.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <limits>
#include <sstream>

using Catch::Matchers::ContainsSubstring;
using flightlog::JsonReportWriter;
using flightlog::ReportField;
using flightlog::ReportWriter;
using flightlog::SummaryReport;
using flightlog::TextReportWriter;

namespace {

// report'u writer ile metne çevirir.
std::string render(const ReportWriter& writer, const SummaryReport& report) {
    // Yazılan metin
    std::ostringstream output;
    writer.write(report, output);
    return output.str();
}

// Bir sayı, bir eksik değer ve tek satırlı tablo içeren örnek rapor.
SummaryReport sampleReport() {
    // Kurulan rapor
    SummaryReport report;
    report.fields.push_back({"max_altitude_m", "En yüksek irtifa", "m", 30.5});
    report.fields.push_back({"distance_m", "Mesafe", "m", {}});
    report.tables.push_back({"modes", "Mod değişimleri", {{{"time_s", "", "s", 1.5}, {"name", "", "", std::string("RTL")}}}});
    return report;
}

}  // namespace

TEST_CASE("JSON raporu makinenin okuyacağı biçimdedir", "[report]") {
    CHECK(render(JsonReportWriter(), sampleReport()) ==
          "{\n"
          "  \"max_altitude_m\": 30.5,\n"
          "  \"distance_m\": null,\n"
          "  \"modes\": [\n"
          "    {\"time_s\": 1.5, \"name\": \"RTL\"}\n"
          "  ]\n"
          "}\n");
}

TEST_CASE("JSON raporu boş tabloyu ve boş raporu geçerli yazar", "[report]") {
    // Yalnızca boş tablosu olan rapor
    SummaryReport report;
    report.tables.push_back({"errors", "Hatalar", {}});

    CHECK(render(JsonReportWriter(), report) == "{\n  \"errors\": []\n}\n");
    CHECK(render(JsonReportWriter(), SummaryReport{}) == "{}\n");
}

TEST_CASE("JSON raporu özel karakterleri kaçışlar", "[report]") {
    // Tırnak, ters bölü, satır sonu ve denetim karakteri içeren metin
    SummaryReport report;
    report.fields.push_back({"text", "", "", std::string("a\"b\\c\nd\x01ü")});

    CHECK(render(JsonReportWriter(), report) == "{\n  \"text\": \"a\\\"b\\\\c\\nd\\u0001ü\"\n}\n");
}

TEST_CASE("JSON raporu sonlu olmayan sayıyı null yazar", "[report]") {
    // NaN ve sonsuz değerli rapor
    SummaryReport report;
    report.fields.push_back({"a", "", "", std::numeric_limits<double>::quiet_NaN()});
    report.fields.push_back({"b", "", "", std::numeric_limits<double>::infinity()});
    report.fields.push_back({"c", "", "", std::int64_t{7}});

    CHECK(render(JsonReportWriter(), report) == "{\n  \"a\": null,\n  \"b\": null,\n  \"c\": 7\n}\n");
}

TEST_CASE("Metin raporu değerleri etiket ve birimle hizalar", "[report]") {
    CHECK(render(TextReportWriter(), sampleReport()) ==
          "En yüksek irtifa  30.50 m\n"
          "Mesafe            -\n"
          "\n"
          "Mod değişimleri\n"
          "  1.50 s  RTL\n");
}

TEST_CASE("Metin raporu boş tabloda yok, satır içi etiketlerde adı yazar", "[report]") {
    // Biri boş, biri etiketli iki tablo
    SummaryReport report;
    report.tables.push_back({"empty", "Boş", {}});
    report.tables.push_back({"errors", "Hatalar", {{{"code", "kod", "", std::int64_t{2}}}}});
    // Raporun metni
    const std::string text = render(TextReportWriter(), report);

    CHECK_THAT(text, ContainsSubstring("Boş\n  yok\n"));
    CHECK_THAT(text, ContainsSubstring("Hatalar\n  kod 2\n"));
}
