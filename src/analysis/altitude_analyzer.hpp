// En yüksek irtifayı bulur.
#pragma once

#include "analysis/primary_instance_filter.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// Kalkış noktasına göre irtifayı POS'tan, o yoksa BARO'dan alır.
class AltitudeAnalyzer : public Analyzer {
public:
    void onMessage(const Message& message) override;
    void contribute(SummaryReport& report) const override;

private:
    std::optional<double> maximumPositionAltitude_;   // POS mesajlarındaki en yüksek irtifa (m)
    std::optional<double> maximumBarometerAltitude_;  // BARO mesajlarındaki en yüksek irtifa (m)
    PrimaryInstanceFilter barometerFilter_;           // Çift barometre varsa ilkini seçer
};

}  // namespace flightlog
