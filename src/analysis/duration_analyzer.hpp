// Uçuş süresini hesaplar.
#pragma once

#include "analysis/flight_phase_tracker.hpp"
#include "flightlog/analyzer.hpp"

namespace flightlog {

// Motorların arm edilmiş olduğu toplam süreyi raporlar.
class DurationAnalyzer : public Analyzer {
public:
    // Mesajı uçuş durumunu izleyen parçaya verir.
    void onMessage(const Message& message) override;

    // Toplam uçuş süresini rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    FlightPhaseTracker phaseTracker_;  // Uçuş aralıklarını bulan parça
};

}  // namespace flightlog
