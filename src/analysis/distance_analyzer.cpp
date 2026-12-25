#include "analysis/distance_analyzer.hpp"

#include "analysis/extremes.hpp"
#include "analysis/field_aliases.hpp"
#include "analysis/geo.hpp"

namespace flightlog {

namespace {

// Bundan kısa hareketler GPS gürültüsü sayılır (m)
constexpr double kMinimumStepMeters = 1.0;

}  // namespace

void DistanceAnalyzer::onMessage(const Message& message) {
    if (!fixFilter_.accepts(message)) {
        return;
    }
    // Mesajdaki enlem ve boylam
    const std::optional<double> latitude = fields::number(message, fields::kLatitude);
    const std::optional<double> longitude = fields::number(message, fields::kLongitude);
    if (!latitude.has_value() || !longitude.has_value()) {
        return;
    }
    if (!lastPosition_.has_value()) {
        lastPosition_ = Position{*latitude, *longitude};
        return;
    }
    // Son kabul edilen noktaya uzaklık. Küçük adımda nokta değişmez, bu yüzden yavaş hareket de birikir.
    const double stepMeters =
        haversineMeters(lastPosition_->latitude, lastPosition_->longitude, *latitude, *longitude);
    if (stepMeters >= kMinimumStepMeters) {
        totalMeters_ += stepMeters;
        lastPosition_ = Position{*latitude, *longitude};
    }
}

void DistanceAnalyzer::contribute(SummaryReport& report) const {
    // Hiç güvenilir konum yoksa mesafe sıfır değil, bilinmiyordur
    const std::optional<double> distance =
        lastPosition_.has_value() ? std::optional<double>(totalMeters_) : std::nullopt;
    report.fields.push_back({"distance_m", "Mesafe", "m", toScalar(distance)});
}

}  // namespace flightlog
