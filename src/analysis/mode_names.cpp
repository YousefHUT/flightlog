#include "analysis/mode_names.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace flightlog {

namespace {

// Bir modun numarası ve adı.
struct ModeEntry {
    int number;             // MODE mesajındaki numara
    std::string_view name;  // ArduPilot kaynak kodundaki ad
};

// Kaynak: ArduPilot ArduCopter/mode.h
constexpr std::array<ModeEntry, 26> kCopterModes{{
    {0, "STABILIZE"}, {1, "ACRO"}, {2, "ALT_HOLD"}, {3, "AUTO"}, {4, "GUIDED"}, {5, "LOITER"}, {6, "RTL"},
    {7, "CIRCLE"}, {9, "LAND"}, {11, "DRIFT"}, {13, "SPORT"}, {14, "FLIP"}, {15, "AUTOTUNE"}, {16, "POSHOLD"},
    {17, "BRAKE"}, {18, "THROW"}, {19, "AVOID_ADSB"}, {20, "GUIDED_NOGPS"}, {21, "SMART_RTL"}, {22, "FLOWHOLD"},
    {23, "FOLLOW"}, {24, "ZIGZAG"}, {25, "SYSTEMID"}, {26, "AUTOROTATE"}, {27, "AUTO_RTL"}, {28, "TURTLE"},
}};

// Kaynak: ArduPilot ArduPlane/mode.h
constexpr std::array<ModeEntry, 27> kPlaneModes{{
    {0, "MANUAL"}, {1, "CIRCLE"}, {2, "STABILIZE"}, {3, "TRAINING"}, {4, "ACRO"}, {5, "FLY_BY_WIRE_A"},
    {6, "FLY_BY_WIRE_B"}, {7, "CRUISE"}, {8, "AUTOTUNE"}, {10, "AUTO"}, {11, "RTL"}, {12, "LOITER"},
    {13, "TAKEOFF"}, {14, "AVOID_ADSB"}, {15, "GUIDED"}, {16, "INITIALISING"}, {17, "QSTABILIZE"},
    {18, "QHOVER"}, {19, "QLOITER"}, {20, "QLAND"}, {21, "QRTL"}, {22, "QAUTOTUNE"}, {23, "QACRO"},
    {24, "THERMAL"}, {25, "LOITER_ALT_QLAND"}, {26, "AUTOLAND"}, {27, "GLIDE"},
}};

// Kaynak: ArduPilot Rover/mode.h
constexpr std::array<ModeEntry, 14> kRoverModes{{
    {0, "MANUAL"}, {1, "ACRO"}, {3, "STEERING"}, {4, "HOLD"}, {5, "LOITER"}, {6, "FOLLOW"}, {7, "SIMPLE"},
    {8, "DOCK"}, {9, "CIRCLE"}, {10, "AUTO"}, {11, "RTL"}, {12, "SMART_RTL"}, {15, "GUIDED"},
    {16, "INITIALISING"},
}};

// modes tablosunda modeNumber numaralı modun adını arar.
// Size: tablonun eleman sayısı
template <std::size_t Size>
std::optional<std::string_view> findName(const std::array<ModeEntry, Size>& modes, int modeNumber) {
    // mode: tablodaki sıradaki mod
    for (const ModeEntry& mode : modes) {
        if (mode.number == modeNumber) {
            return mode.name;
        }
    }
    return std::nullopt;
}

// Araç türüne göre doğru tabloda arama yapar.
std::optional<std::string_view> findName(VehicleType vehicleType, int modeNumber) {
    switch (vehicleType) {
        case VehicleType::Copter: return findName(kCopterModes, modeNumber);
        case VehicleType::Plane: return findName(kPlaneModes, modeNumber);
        case VehicleType::Rover: return findName(kRoverModes, modeNumber);
        case VehicleType::Unknown: break;
    }
    return std::nullopt;
}

}  // namespace

std::string modeName(VehicleType vehicleType, int modeNumber) {
    // Tabloda bulunan ad; bilinmiyorsa boş
    const std::optional<std::string_view> name = findName(vehicleType, modeNumber);
    return name.has_value() ? std::string(*name) : "MODE_" + std::to_string(modeNumber);
}

}  // namespace flightlog
