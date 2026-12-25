#include "analysis/duration_analyzer.hpp"

#include "analysis/extremes.hpp"

namespace flightlog {

void DurationAnalyzer::onMessage(const Message& message) {
    phaseTracker_.observe(message);
}

void DurationAnalyzer::contribute(SummaryReport& report) const {
    report.fields.push_back({"flight_time_s", "Uçuş süresi", "s", toScalar(phaseTracker_.flightSeconds())});
}

}  // namespace flightlog
