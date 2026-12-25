#include "export/json_report_writer.hpp"

#include "export/value_formatter.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <ostream>

namespace flightlog {

namespace {

// text'i JSON metni olarak, tırnakları ve kaçışlarıyla döndürür.
std::string quoteText(const std::string& text) {
    // Kaçışlanmış metin
    std::string quoted = "\"";
    // character: metnin sıradaki baytı
    for (const char character : text) {
        if (character == '"' || character == '\\') {
            quoted += '\\';
            quoted += character;
        } else if (character == '\n') {
            quoted += "\\n";
        } else if (static_cast<unsigned char>(character) < 0x20) {
            // \u0000 biçimindeki kaçış; sondaki sıfır baytı için bir yer fazladır
            std::array<char, 7> escape{};
            std::snprintf(escape.data(), escape.size(), "\\u%04x", static_cast<unsigned>(character));
            quoted += escape.data();
        } else {
            quoted += character;
        }
    }
    return quoted + '"';
}

// Rapor değerini JSON değerine çeviren ziyaretçi.
struct JsonScalarFormatter {
    // Bulunamayan değeri null yazar.
    std::string operator()(std::monostate) const { return "null"; }
    // Sonlu olmayan sayı JSON'da yazılamadığı için null olur.
    std::string operator()(double number) const { return std::isfinite(number) ? formatNumber(number) : "null"; }
    // Tam sayıyı yazar.
    std::string operator()(std::int64_t number) const { return std::to_string(number); }
    // Metni kaçışlayıp tırnak içinde yazar.
    std::string operator()(const std::string& text) const { return quoteText(text); }
};

// field'ı "anahtar": değer biçiminde döndürür.
std::string formatMember(const ReportField& field) {
    return quoteText(field.key) + ": " + std::visit(JsonScalarFormatter{}, field.value);
}

// Tablo satırını tek satırlık JSON nesnesi olarak döndürür.
std::string formatRow(const std::vector<ReportField>& row) {
    // Kurulan nesne
    std::string object = "{";
    // cell: satırın sıradaki hücresi
    for (const ReportField& cell : row) {
        if (object.size() > 1) {
            object += ", ";
        }
        object += formatMember(cell);
    }
    return object + "}";
}

// Tabloyu "anahtar": [satırlar] biçiminde döndürür.
std::string formatTable(const ReportTable& table) {
    // Kurulan dizi
    std::string array = quoteText(table.key) + ": [";
    // index: satırın tablodaki sırası
    for (std::size_t index = 0; index < table.rows.size(); ++index) {
        array += index == 0 ? "\n    " : ",\n    ";
        array += formatRow(table.rows[index]);
    }
    return array + (table.rows.empty() ? "]" : "\n  ]");
}

}  // namespace

void JsonReportWriter::write(const SummaryReport& report, std::ostream& output) const {
    // JSON nesnesinin üyeleri
    std::vector<std::string> members;
    // field: raporun sıradaki tek değeri
    for (const ReportField& field : report.fields) {
        members.push_back(formatMember(field));
    }
    // table: raporun sıradaki tablosu
    for (const ReportTable& table : report.tables) {
        members.push_back(formatTable(table));
    }
    output << '{';
    // index: üyenin nesnedeki sırası
    for (std::size_t index = 0; index < members.size(); ++index) {
        output << (index == 0 ? "\n  " : ",\n  ") << members[index];
    }
    output << (members.empty() ? "}\n" : "\n}\n");
}

}  // namespace flightlog
