#include "analysis/geo.hpp"

#include <algorithm>
#include <cmath>

namespace flightlog {

namespace {

// Dünya'nın ortalama yarıçapı (m)
constexpr double kEarthRadiusMeters = 6371000.0;
// Bir derecenin radyan karşılığı
constexpr double kRadiansPerDegree = 3.14159265358979323846 / 180.0;

}  // namespace

double haversineMeters(double latitude1, double longitude1, double latitude2, double longitude2) {
    // Enlem ve boylam farkının yarısının sinüsü
    const double halfLatitudeSine = std::sin((latitude2 - latitude1) * kRadiansPerDegree / 2.0);
    const double halfLongitudeSine = std::sin((longitude2 - longitude1) * kRadiansPerDegree / 2.0);
    // Haversine formülünün kök içindeki değeri: iki nokta arasındaki kirişin yarısının karesi
    const double halfChordSquared = halfLatitudeSine * halfLatitudeSine +
                                    std::cos(latitude1 * kRadiansPerDegree) * std::cos(latitude2 * kRadiansPerDegree) *
                                        halfLongitudeSine * halfLongitudeSine;
    // Yuvarlama hatası asin'in tanım aralığını aşmasın diye 1 ile sınırlanır
    return 2.0 * kEarthRadiusMeters * std::asin(std::min(1.0, std::sqrt(halfChordSquared)));
}

}  // namespace flightlog
