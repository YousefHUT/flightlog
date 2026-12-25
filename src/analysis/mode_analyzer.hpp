// Uçuş modu değişimlerinin zaman çizelgesini çıkarır.
#pragma once

#include "analysis/vehicle_detector.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>
#include <vector>

namespace flightlog {

// Her mod değişimini zamanı ve mod adıyla raporlar.
class ModeAnalyzer : public Analyzer {
public:
    // Mesajı inceler; ilgisiz mesaj tiplerini yok sayar.
    void onMessage(const Message& message) override;
    // Bulduğu değerleri rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    // Tek bir mod değişimi. Ad saklanmaz, çünkü araç türü daha sonra öğrenilebilir.
    struct ModeChange {
        std::optional<double> seconds;  // Değişimin zamanı (s)
        int modeNumber;                 // Geçilen modun numarası
    };

    VehicleDetector detector_;         // Mod adları için araç türünü bulan parça
    std::vector<ModeChange> changes_;  // Log sırasıyla mod değişimleri
};

}  // namespace flightlog
