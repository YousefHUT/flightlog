// Her DataFlash alan tipini elle hazırlanmış baytlarla sınar.
#include "dataflash/field_decoder.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

using flightlog::FieldValue;
using flightlog::dataflash::decodeField;
using flightlog::dataflash::fieldSize;

namespace {

// Tek bir alan tipi için girdi baytları ve beklenen sonuç.
struct DecodeCase {
    char typeCode;                    // DataFlash tip karakteri
    std::size_t size;                 // Tipin bayt cinsinden boyutu
    std::vector<std::uint8_t> bytes;  // Logdaki baytlar; kısa verilirse sıfırla tamamlanır
    FieldValue expected;              // Çözülmesi beklenen değer
};

// firstValues dizisini DataFlash dizisinin 32 elemanına sıfırla tamamlar.
std::vector<std::int16_t> paddedArray(const std::vector<std::int16_t>& firstValues) {
    // Sıfırlarla dolu tam boy dizi
    std::vector<std::int16_t> elements(32, 0);
    std::copy(firstValues.begin(), firstValues.end(), elements.begin());
    return elements;
}

// 21 alan tipinin sınır değerlerini içeren sınama tablosu.
std::vector<DecodeCase> decodeCases() {
    return {
        {'b', 1, {0xFF}, std::int64_t{-1}},
        {'B', 1, {0xFF}, std::uint64_t{255}},
        {'M', 1, {0x05}, std::uint64_t{5}},
        {'h', 2, {0xFE, 0xFF}, std::int64_t{-2}},
        {'H', 2, {0xFE, 0xFF}, std::uint64_t{65534}},
        {'i', 4, {0xFF, 0xFF, 0xFF, 0xFF}, std::int64_t{-1}},
        {'I', 4, {0xFF, 0xFF, 0xFF, 0xFF}, std::uint64_t{4294967295U}},
        {'q', 8, std::vector<std::uint8_t>(8, 0xFF), std::int64_t{-1}},
        {'Q', 8, std::vector<std::uint8_t>(8, 0xFF), std::numeric_limits<std::uint64_t>::max()},
        {'g', 2, {0x40, 0x4A}, 12.5},
        {'f', 4, {0x00, 0x00, 0x48, 0x41}, 12.5},
        {'d', 8, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x29, 0x40}, 12.5},
        {'c', 2, {0xD2, 0x04}, 12.34},
        {'C', 2, {0xD2, 0x04}, 12.34},
        {'C', 2, {0xFF, 0xFF}, 655.35},
        {'e', 4, {0xFF, 0xFF, 0xFF, 0xFF}, -0.01},
        {'E', 4, {0xFF, 0xFF, 0xFF, 0xFF}, 42949672.95},
        {'L', 4, {0x4C, 0x52, 0x40, 0x1C}, 47.397742},
        {'L', 4, {0x40, 0x80, 0x1A, 0xB7}, -122.3},
        {'n', 4, {0x47, 0x50, 0x53}, std::string("GPS")},
        {'N', 16, {0x47, 0x50, 0x53}, std::string("GPS")},
        {'Z', 64, {0x47, 0x50, 0x53}, std::string("GPS")},
        {'n', 4, {0x41, 0x42, 0x43, 0x44}, std::string("ABCD")},
        {'n', 4, {0x41, 0x00, 0x43, 0x44}, std::string("A")},
        {'n', 4, {0xC3, 0xBC}, std::string("\xC3\xBC")},
        {'n', 4, {0xFC}, std::string("\xC3\xBC")},
        {'a', 64, {0x01, 0x00, 0xFF, 0xFF}, paddedArray({1, -1})},
    };
}

}  // namespace

TEST_CASE("decodeField her tipi doğru çözer", "[field_decoder]") {
    // Sıradaki sınama durumu
    auto decodeCase = GENERATE(from_range(decodeCases()));
    CAPTURE(decodeCase.typeCode, decodeCase.bytes);

    REQUIRE(fieldSize(decodeCase.typeCode) == decodeCase.size);
    decodeCase.bytes.resize(decodeCase.size, 0);
    CHECK(decodeField(decodeCase.typeCode, decodeCase.bytes.data()) == decodeCase.expected);
}

TEST_CASE("fieldSize 21 tipin hepsini tanır, bilinmeyeni reddeder", "[field_decoder]") {
    // typeCode: ArduPilot ve pymavlink'in tanıdığı tip karakterlerinden biri
    for (const char typeCode : std::string("abBghHifIdnNZcCeELMqQ")) {
        CAPTURE(typeCode);
        CHECK(fieldSize(typeCode).has_value());
    }
    CHECK_FALSE(fieldSize('x').has_value());
    CHECK_FALSE(fieldSize('\0').has_value());
    CHECK_FALSE(fieldSize(static_cast<char>(0xFF)).has_value());
}

TEST_CASE("16 bitlik ondalıklı sayının özel değerleri çözülür", "[field_decoder]") {
    // En küçük pozitif (normalleştirilmemiş) sayı: 2^-24
    const std::uint8_t smallestBytes[] = {0x01, 0x00};
    // Eksi iki
    const std::uint8_t minusTwoBytes[] = {0x00, 0xC0};
    // Artı sonsuz
    const std::uint8_t infinityBytes[] = {0x00, 0x7C};
    // Sayı değil (NaN)
    const std::uint8_t nanBytes[] = {0x00, 0x7E};

    CHECK(std::get<double>(decodeField('g', smallestBytes)) == std::ldexp(1.0, -24));
    CHECK(std::get<double>(decodeField('g', minusTwoBytes)) == -2.0);
    CHECK(std::isinf(std::get<double>(decodeField('g', infinityBytes))));
    CHECK(std::isnan(std::get<double>(decodeField('g', nanBytes))));
}
