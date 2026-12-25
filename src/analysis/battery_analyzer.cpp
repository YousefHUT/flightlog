#include "analysis/battery_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

namespace flightlog {

void BatteryAnalyzer::onMessage(const Message& message) {
    if (message.name() != "BAT" || !instanceFilter_.accepts(message)) {
        return;
    }
    // Ölçülen voltaj; sıfır, sensörün henüz okuma yapmadığını gösterir
    const std::optional<double> voltage = fields::number(message, fields::kVoltage);
    if (voltage.has_value() && *voltage > 0.0) {
        keepMinimum(minimumVoltage_, voltage);
    }
}

void BatteryAnalyzer::contribute(SummaryReport& report) const {
    report.fields.push_back({"min_battery_v", "En düşük voltaj", "V", toScalar(minimumVoltage_)});
}

}  // namespace flightlog
