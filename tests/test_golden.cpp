// Altın test: gerçek bir SITL logunda her hücreyi pymavlink'in çıktısıyla karşılaştırır.
#include "support/command_runner.hpp"
#include "support/csv_reader.hpp"

#include <flightlog/dataflash_reader.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <cstdlib>
#include <optional>

using flightlog::testing::CommandResult;
using flightlog::testing::CsvRow;
using flightlog::testing::parseCsv;
using flightlog::testing::readFile;
using flightlog::testing::runFlightlog;

namespace {

// Test verilerinin klasörü; CMake verir
const std::string kDataDirectory = FLIGHTLOG_TEST_DATA_DIR;
// Karşılaştırılan SITL logu
const std::string kLogPath = kDataDirectory + "/sitl_small.bin";

// cell'in tamamı bir sayıysa değerini döndürür.
std::optional<double> parseNumber(const std::string& cell) {
    // Sayının bittiği yer
    char* end = nullptr;
    // Okunan sayı
    const double number = std::strtod(cell.c_str(), &end);
    return !cell.empty() && *end == '\0' ? std::optional<double>(number) : std::nullopt;
}

// İki hücre aynı metinse ya da aynı double değerini gösteriyorsa true döndürür. Tolerans yoktur.
bool cellsMatch(const std::string& actual, const std::string& expected) {
    if (actual == expected) {
        return true;
    }
    // Hücrelerin sayısal değerleri
    const std::optional<double> actualNumber = parseNumber(actual);
    const std::optional<double> expectedNumber = parseNumber(expected);
    if (!actualNumber.has_value() || !expectedNumber.has_value()) {
        return false;
    }
    return *actualNumber == *expectedNumber || (std::isnan(*actualNumber) && std::isnan(*expectedNumber));
}

}  // namespace

TEST_CASE("Çözücü SITL logunda pymavlink ile birebir aynı sonucu verir", "[golden]") {
    // Karşılaştırılan mesaj tipi
    const std::string messageName = GENERATE("GPS", "MODE", "BAT", "BARO", "POS", "MSG", "PARM");
    CAPTURE(messageName);
    // Bizim çıktımız
    const CommandResult result = runFlightlog({"export", kLogPath, messageName});
    REQUIRE(result.exitCode == 0);
    const std::vector<CsvRow> actualRows = parseCsv(result.output);
    // pymavlink'in çıktısı
    const std::vector<CsvRow> expectedRows = parseCsv(readFile(kDataDirectory + "/reference/" + messageName + ".csv"));

    REQUIRE(expectedRows.size() > 1);
    REQUIRE(actualRows.size() == expectedRows.size());
    CHECK(actualRows.front() == expectedRows.front());
    // rowIndex: karşılaştırılan satır; 0 başlıktır
    for (std::size_t rowIndex = 1; rowIndex < expectedRows.size(); ++rowIndex) {
        REQUIRE(actualRows[rowIndex].size() == expectedRows[rowIndex].size());
        // columnIndex: karşılaştırılan sütun
        for (std::size_t columnIndex = 0; columnIndex < expectedRows[rowIndex].size(); ++columnIndex) {
            // Karşılaştırılan hücreler
            const std::string& actualCell = actualRows[rowIndex][columnIndex];
            const std::string& expectedCell = expectedRows[rowIndex][columnIndex];
            if (!cellsMatch(actualCell, expectedCell)) {
                FAIL_CHECK("satır " << rowIndex << ", " << expectedRows.front()[columnIndex] << ": " << actualCell
                                    << " != " << expectedCell);
            }
        }
    }
}

TEST_CASE("Sağlam SITL logunda hiçbir bayt atlanmaz", "[golden]") {
    // SITL logunun okuyucusu
    const std::unique_ptr<flightlog::LogReader> reader =
        flightlog::makeDataflashReader(std::make_unique<flightlog::FileByteSource>(kLogPath));
    // Sıradaki mesaj
    flightlog::Message message;
    while (reader->next(message)) {
    }

    CHECK(reader->statistics().messageCount == 36779);
    CHECK(reader->statistics().skippedBytes == 0);
    CHECK(reader->statistics().undecodedMessages == 0);
    CHECK_FALSE(reader->statistics().truncated);
}
