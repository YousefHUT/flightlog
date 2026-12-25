#include "export/text_report_writer.hpp"

#include "core/text_encoding.hpp"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <sstream>

namespace flightlog {

namespace {

// Rapor değerini okunur metne çeviren ziyaretçi.
struct TextScalarFormatter {
    // Bulunamayan değeri "-" yazar.
    std::string operator()(std::monostate) const { return "-"; }
    // Ondalıklı sayıyı iki basamağa yuvarlar.
    std::string operator()(double number) const {
        // Yuvarlanmış sayı
        std::ostringstream rounded;
        rounded << std::fixed << std::setprecision(2) << number;
        return rounded.str();
    }
    // Tam sayıyı yazar.
    std::string operator()(std::int64_t number) const { return std::to_string(number); }
    // Metni olduğu gibi döndürür.
    std::string operator()(const std::string& text) const { return text; }
};

// Değeri birimiyle döndürür; değer yoksa birim yazılmaz.
std::string formatWithUnit(const ReportField& field) {
    // Birimsiz değer
    const std::string text = std::visit(TextScalarFormatter{}, field.value);
    // Yanına birim yazılacak bir değer var mı
    const bool showUnit = !field.unit.empty() && !std::holds_alternative<std::monostate>(field.value);
    return showUnit ? text + " " + field.unit : text;
}

// Tablo hücresini, varsa etiketiyle döndürür.
std::string formatCell(const ReportField& cell) {
    return cell.label.empty() ? formatWithUnit(cell) : cell.label + " " + formatWithUnit(cell);
}

// Tek değerleri, değer sütunu hizalı olacak biçimde yazar.
void writeFields(const std::vector<ReportField>& fields, std::ostream& output) {
    // En uzun etiketin karakter sayısı
    std::size_t labelWidth = 0;
    // field: raporun sıradaki tek değeri
    for (const ReportField& field : fields) {
        labelWidth = std::max(labelWidth, characterCount(field.label));
    }
    for (const ReportField& field : fields) {
        output << field.label << std::string(labelWidth - characterCount(field.label) + 2, ' ') << formatWithUnit(field)
               << '\n';
    }
}

// Tabloyu başlığı ve girintili satırlarıyla yazar.
void writeTable(const ReportTable& table, std::ostream& output) {
    output << '\n' << table.label << '\n';
    if (table.rows.empty()) {
        output << "  yok\n";
    }
    // row: tablonun sıradaki satırı
    for (const std::vector<ReportField>& row : table.rows) {
        // cell: satırın sıradaki hücresi
        for (const ReportField& cell : row) {
            output << "  " << formatCell(cell);
        }
        output << '\n';
    }
}

}  // namespace

void TextReportWriter::write(const SummaryReport& report, std::ostream& output) const {
    writeFields(report.fields, output);
    // table: raporun sıradaki tablosu
    for (const ReportTable& table : report.tables) {
        writeTable(table, output);
    }
}

}  // namespace flightlog
