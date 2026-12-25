// En büyük ve en küçük değeri takip etmek ve rapora yazmak için küçük yardımcılar.
#pragma once

#include "flightlog/summary_report.hpp"

#include <cmath>
#include <optional>

namespace flightlog {

// candidate doluysa, sayıysa ve maximum'dan büyükse maximum'u günceller.
inline void keepMaximum(std::optional<double>& maximum, const std::optional<double>& candidate) {
    if (candidate.has_value() && !std::isnan(*candidate) && (!maximum.has_value() || *candidate > *maximum)) {
        maximum = candidate;
    }
}

// candidate doluysa, sayıysa ve minimum'dan küçükse minimum'u günceller.
inline void keepMinimum(std::optional<double>& minimum, const std::optional<double>& candidate) {
    if (candidate.has_value() && !std::isnan(*candidate) && (!minimum.has_value() || *candidate < *minimum)) {
        minimum = candidate;
    }
}

// Boş olabilen sayıyı rapor değerine çevirir; boşsa "bulunamadı" olur.
inline ReportScalar toScalar(const std::optional<double>& number) {
    return number.has_value() ? ReportScalar{*number} : ReportScalar{};
}

}  // namespace flightlog
