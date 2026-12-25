#include "analysis/vehicle_detector.hpp"

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace flightlog {

namespace {

// Açılış metninin başlangıcı ve gösterdiği araç türü.
struct Banner {
    std::string_view prefix;  // Metnin başındaki yazılım adı
    VehicleType vehicleType;  // Karşılık gelen tür
};

// ArduPilot'un araç yazılımlarının açılış metinleri; eski Rover sürümleri "Ardu" ön ekini yazmaz
constexpr std::array<Banner, 4> kBanners{{
    {"ArduCopter", VehicleType::Copter},
    {"ArduPlane", VehicleType::Plane},
    {"ArduRover", VehicleType::Rover},
    {"Rover V", VehicleType::Rover},
}};

}  // namespace

void VehicleDetector::observe(const Message& message) {
    if (vehicleType_ != VehicleType::Unknown || message.name() != "MSG") {
        return;
    }
    // Mesajın metni
    const std::string text = message.text("Message").value_or("");
    // banner: tanınan açılış metinlerinden biri
    for (const Banner& banner : kBanners) {
        if (text.compare(0, banner.prefix.size(), banner.prefix) == 0) {
            vehicleType_ = banner.vehicleType;
            return;
        }
    }
}

VehicleType VehicleDetector::vehicleType() const {
    return vehicleType_;
}

}  // namespace flightlog
