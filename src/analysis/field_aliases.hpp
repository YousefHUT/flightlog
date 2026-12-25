// Analizlerin aradığı alanların logdaki adları. ArduPilot sürümleri arasında değişen adlar yalnızca burada durur.
#pragma once

#include "flightlog/message.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace flightlog::fields {

// Bir alanın olası adları; ilk bulunan kullanılır. Boş yerler yok sayılır.
using Aliases = std::array<std::string_view, 3>;

inline constexpr Aliases kTime{"TimeUS"};                           // Açılıştan beri geçen süre (mikrosaniye)
inline constexpr Aliases kTimeMilliseconds{"TimeMS"};               // Aynı süre, 2014 ve öncesinde (milisaniye)
inline constexpr Aliases kGpsBoardTime{"T"};                        // Eski GPS mesajında aracın saati (milisaniye)
inline constexpr Aliases kInstance{"I", "Inst", "Instance"};        // Sensör numarası
inline constexpr Aliases kArmState{"ArmState"};                     // 1 arm, 0 disarm
inline constexpr Aliases kEventId{"Id"};                            // EV olayının numarası
inline constexpr Aliases kRelativeAltitude{"RelHomeAlt"};           // Kalkış noktasına göre irtifa (m)
inline constexpr Aliases kBarometerAltitude{"Alt"};                 // Barometre irtifası (m)
inline constexpr Aliases kFixStatus{"Status"};                      // GPS kilit durumu
inline constexpr Aliases kGroundSpeed{"Spd"};                       // Yer hızı (m/s)
inline constexpr Aliases kSatelliteCount{"NSats"};                  // Görülen uydu sayısı
inline constexpr Aliases kLatitude{"Lat"};                          // Enlem (derece)
inline constexpr Aliases kLongitude{"Lng"};                         // Boylam (derece)
inline constexpr Aliases kVoltage{"Volt"};                          // Batarya voltajı (V)
inline constexpr Aliases kModeNumber{"ModeNum", "Mode"};            // Uçuş modunun numarası
inline constexpr Aliases kErrorSubsystem{"Subsys"};                 // Hatayı veren alt sistem
inline constexpr Aliases kErrorCode{"ECode"};                       // Hata kodu; 0 düzeldi

// message içinde aliases'tan ilk bulunan alanı sayı olarak döndürür; hiçbiri yoksa boştur.
std::optional<double> number(const Message& message, const Aliases& aliases);

// Mesajın araç açılışından beri geçen zamanını saniye olarak döndürür; zaman alanı yoksa boştur.
std::optional<double> seconds(const Message& message);

}  // namespace flightlog::fields
