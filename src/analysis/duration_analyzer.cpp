#include "analysis/duration_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

#include <algorithm>

namespace flightlog {

void DurationAnalyzer::onMessage(const Message& message) {
    // Mesajın zamanı; zamansız mesajlar (FMT) süreyi etkilemez
    const std::optional<double> messageSeconds = fields::seconds(message);
    if (!messageSeconds.has_value()) {
        return;
    }
    lastSeconds_ = std::max(lastSeconds_, *messageSeconds);
    // Arm durumu; ARM mesajı değilse boş
    const std::optional<double> armState =
        message.name() == "ARM" ? fields::number(message, fields::kArmState) : std::nullopt;
    if (!armState.has_value()) {
        return;
    }
    completedSeconds_ = completedSeconds_.value_or(0.0);
    if (*armState != 0.0 && !armedSince_.has_value()) {
        armedSince_ = messageSeconds;
    } else if (*armState == 0.0 && armedSince_.has_value()) {
        *completedSeconds_ += *messageSeconds - *armedSince_;
        armedSince_.reset();
    }
}

void DurationAnalyzer::contribute(SummaryReport& report) const {
    // Biten uçuşlar ve varsa log bittiğinde süren uçuş
    std::optional<double> flightSeconds = completedSeconds_;
    if (armedSince_.has_value()) {
        flightSeconds = completedSeconds_.value_or(0.0) + lastSeconds_ - *armedSince_;
    }
    report.fields.push_back({"flight_time_s", "Uçuş süresi", "s", toScalar(flightSeconds)});
}

}  // namespace flightlog
