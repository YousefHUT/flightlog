// Bayt kaynaklarını ve tamponlu imleci sınar.
#include "core/byte_cursor.hpp"

#include <flightlog/byte_source.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using flightlog::ByteCursor;
using flightlog::ByteSource;
using flightlog::FileByteSource;
using flightlog::MemoryByteSource;

namespace {

// Her okumada en çok üç bayt veren kaynak; yavaş veya parçalı okumayı taklit eder.
class TricklingByteSource : public ByteSource {
public:
    // bytes: verilecek baytlar
    explicit TricklingByteSource(std::vector<std::uint8_t> bytes) : source_(std::move(bytes)) {}

    std::size_t read(std::uint8_t* destination, std::size_t byteCount) override {
        return source_.read(destination, std::min<std::size_t>(byteCount, 3));
    }

private:
    MemoryByteSource source_;  // Baytların asıl kaynağı
};

// 0'dan 250'ye tekrar eden byteCount uzunluğunda bayt dizisi üretir.
std::vector<std::uint8_t> patternBytes(std::size_t byteCount) {
    // Üretilen dizi
    std::vector<std::uint8_t> bytes(byteCount);
    // index: baytın dizideki sırası
    for (std::size_t index = 0; index < byteCount; ++index) {
        bytes[index] = static_cast<std::uint8_t>(index % 251);
    }
    return bytes;
}

}  // namespace

TEST_CASE("ByteCursor tampondan büyük veriyi eksiksiz okur", "[byte_cursor]") {
    // Tamponun birkaç katı büyüklüğünde veri
    const std::vector<std::uint8_t> bytes = patternBytes(200000);
    // Sınanan imleç
    ByteCursor cursor(std::make_unique<MemoryByteSource>(bytes));
    // İmleçten toplanan baytlar
    std::vector<std::uint8_t> collected;

    while (cursor.ensure(7)) {
        collected.insert(collected.end(), cursor.data(), cursor.data() + 7);
        cursor.advance(7);
    }
    collected.insert(collected.end(), cursor.data(), cursor.data() + cursor.available());

    CHECK(collected == bytes);
}

TEST_CASE("ByteCursor parça parça gelen veriyi biriktirir", "[byte_cursor]") {
    // Sınanan imleç
    ByteCursor cursor(std::make_unique<TricklingByteSource>(patternBytes(20)));

    REQUIRE(cursor.ensure(10));
    CHECK(cursor.data()[9] == 9);
}

TEST_CASE("ByteCursor veri yetmeyince kalanı bildirir", "[byte_cursor]") {
    // Sınanan imleç
    ByteCursor cursor(std::make_unique<MemoryByteSource>(patternBytes(5)));

    CHECK_FALSE(cursor.ensure(6));
    CHECK(cursor.available() == 5);
    CHECK(cursor.ensure(5));
}

TEST_CASE("FileByteSource dosyayı okur, açılamayanı bildirir", "[byte_source]") {
    // Test için geçici dosya; rastgele sayı, aynı anda çalışan testlerin çakışmasını önler
    const std::filesystem::path filePath = std::filesystem::temp_directory_path() /
                                           ("flightlog_byte_source_" + std::to_string(std::random_device{}()));
    std::ofstream(filePath, std::ios::binary) << "\x01\x02\x03";
    // Okunan baytlar
    std::vector<std::uint8_t> buffer(10);
    {
        // Sınanan kaynak
        FileByteSource source(filePath.string());
        CHECK(source.read(buffer.data(), buffer.size()) == 3);
        CHECK(buffer[2] == 3);
        CHECK(source.read(buffer.data(), buffer.size()) == 0);
    }
    std::filesystem::remove(filePath);

    CHECK_THROWS_AS(FileByteSource(filePath.string()), std::runtime_error);
    CHECK_THROWS_AS(FileByteSource(std::filesystem::temp_directory_path().string()), std::runtime_error);
}
