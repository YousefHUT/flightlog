#include "export/csv_exporter.hpp"

#include "export/value_formatter.hpp"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace flightlog {

namespace {

// Virgül, tırnak veya satır sonu içeren hücreyi RFC 4180'e göre tırnak içine alır.
std::string quoteCell(const std::string& cell) {
    if (cell.find_first_of(",\"\r\n") == std::string::npos) {
        return cell;
    }
    // Tırnaklanmış hücre
    std::string quoted = "\"";
    // character: hücrenin sıradaki karakteri
    for (const char character : cell) {
        if (character == '"') {
            quoted += '"';
        }
        quoted += character;
    }
    return quoted + '"';
}

}  // namespace

CsvExporter::CsvExporter(std::string messageName, OutputOpener openOutput)
    : messageName_(std::move(messageName)), openOutput_(std::move(openOutput)) {}

void CsvExporter::onMessage(const Message& message) {
    if (message.name() != messageName_) {
        return;
    }
    if (output_ == nullptr) {
        output_ = &openOutput_();
        fieldNames_ = message.schema().fieldNames;
        writeRow(fieldNames_);
    } else if (message.schema().fieldNames != fieldNames_) {
        throw std::runtime_error(messageName_ + " mesajının alanları log içinde değişiyor");
    }
    // Satırın hücreleri
    std::vector<std::string> cells;
    cells.reserve(message.values().size());
    // value: mesajın sıradaki alan değeri
    for (const FieldValue& value : message.values()) {
        cells.push_back(formatValue(value));
    }
    writeRow(cells);
    ++rowCount_;
}

std::uint64_t CsvExporter::rowCount() const {
    return rowCount_;
}

void CsvExporter::writeRow(const std::vector<std::string>& cells) {
    // index: hücrenin satırdaki sırası
    for (std::size_t index = 0; index < cells.size(); ++index) {
        if (index > 0) {
            *output_ << ',';
        }
        *output_ << quoteCell(cells[index]);
    }
    *output_ << '\n';
}

}  // namespace flightlog
