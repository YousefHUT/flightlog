#include "analysis/battery_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

#include <variant>

namespace flightlog {

namespace {

// Eski CURR mesajında voltajın kaç katı saklandığı
constexpr double kCentivoltsPerVolt = 100.0;

// Batarya mesajındaki voltajı volt olarak döndürür; voltaj alanı yoksa boştur.
// Copter 3.5 ve öncesi BAT yerine CURR yazar. Daha eskilerde bu alan tam sayıdır ve santivolt cinsindendir.
std::optional<double> batteryVolts(const Message& message) {
    // Alanın ham değeri
    const std::optional<double> voltage = fields::number(message, fields::kVoltage);
    // Alanın tipi; tam sayı ise santivolttur
    const FieldValue* const rawValue = message.find(fields::kVoltage.front());
    if (voltage.has_value() && message.name() == "CURR" && rawValue != nullptr &&
        !std::holds_alternative<double>(*rawValue)) {
        return *voltage / kCentivoltsPerVolt;
    }
    return voltage;
}

}  // namespace

void BatteryAnalyzer::onMessage(const Message& message) {
    if (message.name() != "BAT" && message.name() != "CURR") {
        return;
    }
    // Ölçülen voltaj; sıfır, sensörün henüz okuma yapmadığını gösterir
    const std::optional<double> voltage = batteryVolts(message);
    if (voltage.has_value() && *voltage > 0.0 && instanceFilter_.accepts(message)) {
        keepMinimum(minimumVoltage_, voltage);
    }
}

void BatteryAnalyzer::contribute(SummaryReport& report) const {
    report.fields.push_back({"min_battery_v", "En düşük voltaj", "V", toScalar(minimumVoltage_)});
}

}  // namespace flightlog
