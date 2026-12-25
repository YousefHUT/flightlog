#include "analysis/flight_only_analyzer.hpp"

#include <utility>

namespace flightlog {

FlightOnlyAnalyzer::FlightOnlyAnalyzer(AnalyzerFactory makeAnalyzer)
    : makeAnalyzer_(std::move(makeAnalyzer)), analyzer_(makeAnalyzer_()) {}

void FlightOnlyAnalyzer::onMessage(const Message& message) {
    if (phaseTracker_.observe(message)) {
        analyzer_ = makeAnalyzer_();
    }
    if (phaseTracker_.mayBeFlying()) {
        analyzer_->onMessage(message);
    }
}

void FlightOnlyAnalyzer::contribute(SummaryReport& report) const {
    analyzer_->contribute(report);
}

}  // namespace flightlog
