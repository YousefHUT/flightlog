// Testlerde bellekte DataFlash logu kurmaya yarar.
#pragma once

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace flightlog::testing {

// Bayt dizisi için kısa ad
using Bytes = std::vector<std::uint8_t>;

// value'yu küçük uçlu (little-endian) baytlara çevirir. Test bilgisayarının küçük uçlu olduğu varsayılır.
// Value: çevrilecek sayı tipi
template <typename Value>
Bytes toBytes(Value value) {
    // Sayının baytları
    Bytes bytes(sizeof(Value));
    std::memcpy(bytes.data(), &value, sizeof(Value));
    return bytes;
}

// text'i length bayta sıfırla tamamlar.
inline Bytes paddedText(const std::string& text, std::size_t length) {
    // Metnin baytları
    Bytes bytes(text.begin(), text.end());
    bytes.resize(length, 0);
    return bytes;
}

// parts içindeki bayt dizilerini sırayla birleştirir.
inline Bytes concat(const std::vector<Bytes>& parts) {
    // Birleşik dizi
    Bytes joined;
    // part: eklenen parça
    for (const Bytes& part : parts) {
        joined.insert(joined.end(), part.begin(), part.end());
    }
    return joined;
}

// FMT mesajının 86 baytlık gövdesini kurar.
// typeId: tanımlanan tip; totalLength: başlık dahil mesaj uzunluğu; name, typeCodes, columns: şema
inline Bytes formatBody(std::uint8_t typeId, std::uint8_t totalLength, const std::string& name,
                        const std::string& typeCodes, const std::string& columns) {
    return concat({{typeId, totalLength}, paddedText(name, 4), paddedText(typeCodes, 16), paddedText(columns, 64)});
}

// Mesajları art arda ekleyerek log kurar.
class LogBuilder {
public:
    // Bir FMT mesajı ekler; parametreler formatBody ile aynıdır.
    LogBuilder& addFormat(std::uint8_t typeId, const std::string& name, const std::string& typeCodes,
                          const std::string& columns, std::uint8_t totalLength) {
        return addMessage(128, formatBody(typeId, totalLength, name, typeCodes, columns));
    }

    // typeId tipinde, gövdesi body olan bir mesaj ekler.
    LogBuilder& addMessage(std::uint8_t typeId, const Bytes& body) {
        addRaw({0xA3, 0x95, typeId});
        return addRaw(body);
    }

    // Baytları olduğu gibi ekler; bozuk veri üretmek için kullanılır.
    LogBuilder& addRaw(const Bytes& bytes) {
        bytes_.insert(bytes_.end(), bytes.begin(), bytes.end());
        return *this;
    }

    // Kurulan logun baytlarını döndürür.
    Bytes build() const { return bytes_; }

private:
    Bytes bytes_;  // Şimdiye kadar eklenen baytlar
};

}  // namespace flightlog::testing
