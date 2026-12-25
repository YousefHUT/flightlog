// En yüksek yer hızını bulur.
#pragma once

#include "analysis/gps_fix_filter.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// 3B kilitli GPS mesajlarındaki en yüksek yer hızını tutar.
class SpeedAnalyzer : public Analyzer {
public:
    // Mesajı inceler; ilgisiz mesaj tiplerini yok sayar.
    void onMessage(const Message& message) override;
    // Bulduğu değerleri rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    GpsFixFilter fixFilter_;              // Güvenilir GPS mesajlarını seçer
    std::optional<double> maximumSpeed_;  // Şimdiye kadarki en yüksek hız (m/s)
};

}  // namespace flightlog
