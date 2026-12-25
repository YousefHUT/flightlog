#include "analysis/speed_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

namespace flightlog {

void SpeedAnalyzer::onMessage(const Message& message) {
    if (fixFilter_.accepts(message)) {
        keepMaximum(maximumSpeed_, fields::number(message, fields::kGroundSpeed));
    }
}

void SpeedAnalyzer::contribute(SummaryReport& report) const {
    report.fields.push_back({"max_ground_speed_mps", "En yüksek yer hızı", "m/s", toScalar(maximumSpeed_)});
}

}  // namespace flightlog
