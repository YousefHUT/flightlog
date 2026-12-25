#include "analysis/satellite_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"

namespace flightlog {

void SatelliteAnalyzer::onMessage(const Message& message) {
    if (fixFilter_.accepts(message)) {
        keepMinimum(minimumCount_, fields::number(message, fields::kSatelliteCount));
    }
}

void SatelliteAnalyzer::contribute(SummaryReport& report) const {
    // Tam sayı olarak uydu sayısı; bulunamadıysa boş
    ReportScalar count;
    if (minimumCount_.has_value()) {
        count = static_cast<std::int64_t>(*minimumCount_);
    }
    report.fields.push_back({"min_satellites", "En düşük uydu sayısı", "", count});
}

}  // namespace flightlog
