// En düşük uydu sayısını bulur.
#pragma once

#include "analysis/gps_fix_filter.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// 3B kilit varken görülen en düşük uydu sayısını tutar.
class SatelliteAnalyzer : public Analyzer {
public:
    void onMessage(const Message& message) override;
    void contribute(SummaryReport& report) const override;

private:
    GpsFixFilter fixFilter_;               // Güvenilir GPS mesajlarını seçer
    std::optional<double> minimumCount_;  // Şimdiye kadarki en düşük uydu sayısı
};

}  // namespace flightlog
