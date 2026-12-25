#include "analysis/gps_fix_filter.hpp"

#include "analysis/field_aliases.hpp"

namespace flightlog {

namespace {

// ArduPilot'ta 3B konum kilidini gösteren en küçük durum değeri
constexpr double kMinimumFixStatus = 3.0;

}  // namespace

bool GpsFixFilter::accepts(const Message& message) {
    return message.name() == "GPS" && instanceFilter_.accepts(message) &&
           fields::number(message, fields::kFixStatus).value_or(0.0) >= kMinimumFixStatus;
}

}  // namespace flightlog
