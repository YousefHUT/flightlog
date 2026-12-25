// En düşük batarya voltajını bulur.
#pragma once

#include "analysis/primary_instance_filter.hpp"
#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// İlk bataryanın sıfırdan büyük en düşük voltajını tutar.
class BatteryAnalyzer : public Analyzer {
public:
    void onMessage(const Message& message) override;
    void contribute(SummaryReport& report) const override;

private:
    PrimaryInstanceFilter instanceFilter_;  // Çift batarya varsa ilkini seçer
    std::optional<double> minimumVoltage_;  // Şimdiye kadarki en düşük voltaj (V)
};

}  // namespace flightlog
