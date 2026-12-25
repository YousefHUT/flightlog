#include "analysis/field_aliases.hpp"

namespace flightlog::fields {

namespace {

// Bir saniyedeki mikrosaniye sayısı
constexpr double kMicrosecondsPerSecond = 1e6;
// Bir saniyedeki milisaniye sayısı
constexpr double kMillisecondsPerSecond = 1e3;

}  // namespace

std::optional<double> number(const Message& message, const Aliases& aliases) {
    // alias: alanın olası adlarından biri
    for (const std::string_view alias : aliases) {
        if (alias.empty()) {
            break;
        }
        // Bu adla bulunan değer
        const std::optional<double> value = message.number(alias);
        if (value.has_value()) {
            return value;
        }
    }
    return std::nullopt;
}

std::optional<double> seconds(const Message& message) {
    // Mikrosaniye olarak zaman
    const std::optional<double> microseconds = number(message, kTime);
    if (microseconds.has_value()) {
        return *microseconds / kMicrosecondsPerSecond;
    }
    // Eski GPS mesajlarında (GPS, GPS2) TimeMS, GPS haftasının saatidir; aracın saati T alanındadır
    const bool isGps = message.name().compare(0, 3, "GPS") == 0;
    // Milisaniye olarak zaman
    const std::optional<double> milliseconds = number(message, isGps ? kGpsBoardTime : kTimeMilliseconds);
    return milliseconds.has_value() ? std::optional<double>(*milliseconds / kMillisecondsPerSecond) : std::nullopt;
}

}  // namespace flightlog::fields
