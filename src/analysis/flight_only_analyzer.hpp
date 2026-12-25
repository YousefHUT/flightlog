// Başka bir analizi yalnızca uçuş sırasındaki mesajlarla çalıştırır.
#pragma once

#include "analysis/flight_phase_tracker.hpp"
#include "flightlog/analyzer.hpp"

#include <functional>
#include <memory>

namespace flightlog {

// Yerde geçen süreyi eleyen sarmalayıcı (decorator). İçteki analiz uçuş durumunu bilmek zorunda kalmaz.
// Logda arm bilgisi hiç yoksa logun tamamı kullanılır.
class FlightOnlyAnalyzer : public Analyzer {
public:
    // İçteki analizi sıfırdan kuran fonksiyon
    using AnalyzerFactory = std::function<std::unique_ptr<Analyzer>()>;

    // makeAnalyzer: yerde geçen kayıt atılacağı zaman analizi yeniden kurmak için de çağrılır
    explicit FlightOnlyAnalyzer(AnalyzerFactory makeAnalyzer);

    // Uçuş sırasındaki mesajı içteki analize iletir, diğerlerini eler.
    void onMessage(const Message& message) override;

    // İçteki analizin bulduklarını rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    AnalyzerFactory makeAnalyzer_;        // İçteki analizi kuran fonksiyon
    std::unique_ptr<Analyzer> analyzer_;  // Uçuş mesajlarını alan analiz
    FlightPhaseTracker phaseTracker_;     // Uçuşun sürüp sürmediğini bulan parça
};

}  // namespace flightlog
