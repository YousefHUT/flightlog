// Uçuş modu numaralarını ada çevirir.
#pragma once

#include "analysis/vehicle_detector.hpp"

#include <string>

namespace flightlog {

// vehicleType türündeki araçta modeNumber numaralı modun adını döndürür.
// Araç veya numara bilinmiyorsa "MODE_<numara>" döner.
std::string modeName(VehicleType vehicleType, int modeNumber);

}  // namespace flightlog
