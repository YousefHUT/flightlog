// Testlerde CSV dosyalarını satır ve hücrelere ayırır.
#pragma once

#include <string>
#include <vector>

namespace flightlog::testing {

// Bir CSV satırının hücreleri
using CsvRow = std::vector<std::string>;

// RFC 4180 biçimindeki content'i satırlara ayırır; tırnaklı hücrelerin içindeki satır sonlarını korur.
inline std::vector<CsvRow> parseCsv(const std::string& content) {
    // Tamamlanan satırlar
    std::vector<CsvRow> rows;
    // Doldurulan satır ve hücre
    CsvRow row;
    std::string cell;
    // Şu an tırnaklı bir hücrenin içinde miyiz
    bool insideQuotes = false;
    // index: işlenen karakterin konumu
    for (std::size_t index = 0; index < content.size(); ++index) {
        // İşlenen karakter
        const char character = content[index];
        if (insideQuotes) {
            if (character != '"') {
                cell += character;
            } else if (index + 1 < content.size() && content[index + 1] == '"') {
                cell += '"';
                ++index;
            } else {
                insideQuotes = false;
            }
        } else if (character == '"') {
            insideQuotes = true;
        } else if (character == ',') {
            row.push_back(cell);
            cell.clear();
        } else if (character == '\n') {
            row.push_back(cell);
            cell.clear();
            rows.push_back(row);
            row.clear();
        } else {
            cell += character;
        }
    }
    return rows;
}

}  // namespace flightlog::testing
