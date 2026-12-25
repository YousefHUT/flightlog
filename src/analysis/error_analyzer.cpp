#include "analysis/error_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

namespace flightlog {

namespace {

// Tam sayı olması beklenen alanı rapor değerine çevirir; alan yoksa boştur.
ReportScalar toInteger(const std::optional<double>& number) {
    return number.has_value() ? ReportScalar{static_cast<std::int64_t>(*number)} : ReportScalar{};
}

}  // namespace

ErrorAnalyzer::ErrorAnalyzer() : table_{"errors", "Hatalar", {}} {}

void ErrorAnalyzer::onMessage(const Message& message) {
    if (message.name() != "ERR") {
        return;
    }
    table_.rows.push_back(
        {{"time_s", "", "s", toScalar(fields::seconds(message))},
         {"subsystem", "alt sistem", "", toInteger(fields::number(message, fields::kErrorSubsystem))},
         {"code", "kod", "", toInteger(fields::number(message, fields::kErrorCode))}});
}

void ErrorAnalyzer::contribute(SummaryReport& report) const {
    report.tables.push_back(table_);
}

}  // namespace flightlog
