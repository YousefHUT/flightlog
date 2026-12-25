// Gidilen yolun uzunluğunu hesaplar.
#pragma once

#include "analysis/gps_fix_filter.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// 3B kilitli GPS noktaları arasındaki yatay uzaklıkları toplar.
class DistanceAnalyzer : public Analyzer {
public:
    // Mesajı inceler; ilgisiz mesaj tiplerini yok sayar.
    void onMessage(const Message& message) override;
    // Bulduğu değerleri rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    // Derece olarak bir konum.
    struct Position {
        double latitude;   // Enlem
        double longitude;  // Boylam
    };

    GpsFixFilter fixFilter_;               // Güvenilir GPS mesajlarını seçer
    std::optional<Position> lastPosition_;  // Mesafeye katılan son nokta
    double totalMeters_ = 0.0;             // Toplam mesafe (m)
};

}  // namespace flightlog
