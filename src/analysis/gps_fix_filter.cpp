#include "analysis/gps_fix_filter.hpp"

#include "analysis/field_aliases.hpp"

namespace flightlog {

namespace {

// ArduPilot'ta 3B konum kilidini gösteren en küçük durum değeri
constexpr double kMinimumFixStatus = 3.0;

}  // namespace

bool GpsFixFilter::accepts(const Message& message) {
    // Sensör seçimi en sona bırakılır: kilidi hiç olmayan bir GPS, çalışan ikincinin yerini tutmasın
    return message.name() == "GPS" &&
           fields::number(message, fields::kFixStatus).value_or(0.0) >= kMinimumFixStatus &&
           instanceFilter_.accepts(message);
}

}  // namespace flightlog
