#include "analysis/vehicle_analyzer.hpp"

namespace flightlog {

namespace {

// Araç türünün rapordaki adını döndürür; bilinmiyorsa boştur.
ReportScalar vehicleName(VehicleType vehicleType) {
    switch (vehicleType) {
        case VehicleType::Copter: return std::string("Copter");
        case VehicleType::Plane: return std::string("Plane");
        case VehicleType::Rover: return std::string("Rover");
        case VehicleType::Unknown: break;
    }
    return {};
}

}  // namespace

void VehicleAnalyzer::onMessage(const Message& message) {
    detector_.observe(message);
}

void VehicleAnalyzer::contribute(SummaryReport& report) const {
    report.fields.push_back({"vehicle", "Araç", "", vehicleName(detector_.vehicleType())});
}

}  // namespace flightlog
