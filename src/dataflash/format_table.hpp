// Logdaki FMT mesajlarından, her mesaj tipinin düzenini tutan tabloyu kurar.
#pragma once

#include "flightlog/message.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace flightlog::dataflash {

// FMT mesajının tip numarası
constexpr std::uint8_t kFormatTypeId = 128;
// Mesaj başlığının uzunluğu: 0xA3, 0x95 ve tip numarası
constexpr std::size_t kHeaderLength = 3;

// Bir mesaj tipinin logdaki düzeni.
struct FormatEntry {
    std::size_t bodyLength;                       // Başlıktan sonraki bayt sayısı
    std::string typeCodes;                        // Her alan için bir tip karakteri
    std::shared_ptr<const MessageSchema> schema;  // Mesajın adı ve alan adları
    bool decodable;                               // Uzunluk, tipler ve alan adları birbiriyle tutarlı mı
};

// Tip numarasından mesaj düzenine giden tablo.
class FormatTable {
public:
    // Yalnızca FMT mesajının kendi düzenini bilen tablo kurar.
    FormatTable();

    // 86 baytlık FMT gövdesini okuyup tabloya ekler; aynı numaranın eski tanımını değiştirir.
    // Bildirilen uzunluk başlıktan kısaysa kaydetmez ve false döndürür.
    // FMT'nin kendi tanımı sabittir, yeniden tanımlanırsa yok sayılır.
    bool registerFormat(const std::uint8_t* formatBody);

    // typeId numaralı tipin düzenini, tanımlanmamışsa nullptr döndürür.
    const FormatEntry* find(std::uint8_t typeId) const;

private:
    std::array<std::optional<FormatEntry>, 256> entries_;  // Dizin, mesajın tip numarasıdır
};

}  // namespace flightlog::dataflash
