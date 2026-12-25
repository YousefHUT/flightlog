// DataFlash alan tiplerinin boyutunu bilir ve baytlarını değere çevirir.
#pragma once

#include "flightlog/message.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace flightlog::dataflash {

// typeCode tipindeki bir alanın kaç bayt tuttuğunu döndürür; tip bilinmiyorsa boştur.
std::optional<std::size_t> fieldSize(char typeCode);

// fieldBytes'tan başlayan alanı typeCode tipine göre çözer.
// Önkoşul: fieldSize(typeCode) dolu ve fieldBytes en az o kadar bayt gösteriyor.
// Tip bilinmiyorsa std::invalid_argument fırlatır.
FieldValue decodeField(char typeCode, const std::uint8_t* fieldBytes);

}  // namespace flightlog::dataflash
