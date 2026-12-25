// Alan değerlerini metne çevirir.
#pragma once

#include "flightlog/message.hpp"

#include <string>

namespace flightlog {

// number'ı, geri okunduğunda aynı double'ı veren en kısa biçimde yazar.
std::string formatNumber(double number);

// value'yu metne çevirir. Diziler boşlukla ayrılır, metinler olduğu gibi döner.
std::string formatValue(const FieldValue& value);

}  // namespace flightlog
