// Logdaki hata kayıtlarını listeler.
#pragma once

#include "flightlog/analyzer.hpp"

namespace flightlog {

// Her ERR mesajını zamanı, alt sistemi ve koduyla raporlar. Kod 0, hatanın düzeldiğini gösterir.
class ErrorAnalyzer : public Analyzer {
public:
    // Boş hata tablosuyla başlar.
    ErrorAnalyzer();

    // Mesajı inceler; ilgisiz mesaj tiplerini yok sayar.
    void onMessage(const Message& message) override;
    // Bulduğu değerleri rapora ekler.
    void contribute(SummaryReport& report) const override;

private:
    ReportTable table_;  // Log sırasıyla hatalar
};

}  // namespace flightlog
