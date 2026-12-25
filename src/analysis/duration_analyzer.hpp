// Uçuş süresini hesaplar.
#pragma once

#include "flightlog/analyzer.hpp"

#include <optional>

namespace flightlog {

// ARM mesajlarından motorların arm edilmiş olduğu toplam süreyi bulur.
class DurationAnalyzer : public Analyzer {
public:
    void onMessage(const Message& message) override;
    void contribute(SummaryReport& report) const override;

private:
    std::optional<double> armedSince_;       // Sürmekte olan uçuşun başladığı an (s); disarm iken boş
    std::optional<double> completedSeconds_;  // Biten uçuşların toplam süresi (s); hiç ARM mesajı yoksa boş
    double lastSeconds_ = 0.0;               // Logda görülen en son an (s)
};

}  // namespace flightlog
