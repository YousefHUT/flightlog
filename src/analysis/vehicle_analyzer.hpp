// Araç türünü özete ekler.
#pragma once

#include "analysis/vehicle_detector.hpp"
#include "flightlog/analyzer.hpp"

namespace flightlog {

// Logun hangi tür araçtan geldiğini raporlar.
class VehicleAnalyzer : public Analyzer {
public:
    void onMessage(const Message& message) override;
    void contribute(SummaryReport& report) const override;

private:
    VehicleDetector detector_;  // Araç türünü bulan parça
};

}  // namespace flightlog
