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

// ArduPilot'un araç yazılımlarının açılış metinleri; "Ardu" ile başlamayanlar eski sürümlerdir
constexpr std::array<Banner, 5> kBanners{{
    {"ArduCopter", VehicleType::Copter},
    {"APM:Copter", VehicleType::Copter},
    {"ArduPlane", VehicleType::Plane},
    {"ArduRover", VehicleType::Rover},
    {"Rover V", VehicleType::Rover},
}};

// SYSID_SW_TYPE parametresinin değerleri (ArduPilot Parameters.h içindeki k_software_type)
constexpr double kPlaneSoftwareType = 0.0;
constexpr double kCopterSoftwareType = 10.0;
constexpr double kRoverSoftwareType = 20.0;

}  // namespace

void VehicleDetector::observe(const Message& message) {
    if (vehicleType_ != VehicleType::Unknown) {
        return;
    }
    if (message.name() == "MSG") {
        vehicleType_ = fromBanner(message);
    } else if (message.name() == "PARM") {
        vehicleType_ = fromParameter(message);
    }
}

VehicleType VehicleDetector::vehicleType() const {
    return vehicleType_;
}

VehicleType VehicleDetector::fromBanner(const Message& message) {
    // Mesajın metni
    const std::string text = message.text("Message").value_or("");
    // banner: tanınan açılış metinlerinden biri
    for (const Banner& banner : kBanners) {
        if (text.compare(0, banner.prefix.size(), banner.prefix) == 0) {
            return banner.vehicleType;
        }
    }
    return VehicleType::Unknown;
}

VehicleType VehicleDetector::fromParameter(const Message& message) {
    if (message.text("Name") != "SYSID_SW_TYPE") {
        return VehicleType::Unknown;
    }
    // Yazılım türünün numarası
    const std::optional<double> softwareType = message.number("Value");
    if (softwareType == kPlaneSoftwareType) return VehicleType::Plane;
    if (softwareType == kCopterSoftwareType) return VehicleType::Copter;
    if (softwareType == kRoverSoftwareType) return VehicleType::Rover;
    return VehicleType::Unknown;
}

}  // namespace flightlog
