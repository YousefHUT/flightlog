#include "analysis/mode_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"
#include "analysis/mode_names.hpp"

#include <utility>

namespace flightlog {

void ModeAnalyzer::onMessage(const Message& message) {
    detector_.observe(message);
    // Geçilen modun numarası; MODE mesajı değilse boş
    const std::optional<double> modeNumber =
        message.name() == "MODE" ? fields::number(message, fields::kModeNumber) : std::nullopt;
    // ArduCopter her arm'da geçerli modu yeniden yazar; mod aynıysa bu bir değişim değildir
    if (modeNumber.has_value() && (changes_.empty() || changes_.back().modeNumber != static_cast<int>(*modeNumber))) {
        changes_.push_back({fields::seconds(message), static_cast<int>(*modeNumber)});
    }
}

void ModeAnalyzer::contribute(SummaryReport& report) const {
    // Mod değişimleri tablosu
    ReportTable table{"modes", "Mod değişimleri", {}};
    // change: sıradaki mod değişimi
    for (const ModeChange& change : changes_) {
        table.rows.push_back({{"time_s", "", "s", toScalar(change.seconds)},
                              {"name", "", "", modeName(detector_.vehicleType(), change.modeNumber)}});
    }
    report.tables.push_back(std::move(table));
}

}  // namespace flightlog
