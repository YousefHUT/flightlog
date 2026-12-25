#include "analysis/altitude_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

namespace flightlog {

void AltitudeAnalyzer::onMessage(const Message& message) {
    if (message.name() == "POS") {
        keepMaximum(maximumPositionAltitude_, fields::number(message, fields::kRelativeAltitude));
    } else if (message.name() == "BARO" && barometerFilter_.accepts(message)) {
        keepMaximum(maximumBarometerAltitude_, fields::number(message, fields::kBarometerAltitude));
    }
}

void AltitudeAnalyzer::contribute(SummaryReport& report) const {
    // Değerin alındığı mesaj tipi; irtifa yoksa boş kalır
    ReportScalar source;
    if (maximumPositionAltitude_.has_value()) {
        source = std::string("POS");
    } else if (maximumBarometerAltitude_.has_value()) {
        source = std::string("BARO");
    }
    // Tercih edilen kaynaktaki en yüksek irtifa
    const std::optional<double>& maximumAltitude =
        maximumPositionAltitude_.has_value() ? maximumPositionAltitude_ : maximumBarometerAltitude_;
    report.fields.push_back({"max_altitude_m", "En yüksek irtifa", "m", toScalar(maximumAltitude)});
    report.fields.push_back({"altitude_source", "İrtifa kaynağı", "", source});
}

}  // namespace flightlog
