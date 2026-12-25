#include "analysis/field_aliases.hpp"

namespace flightlog::fields {

namespace {

// Bir saniyedeki mikrosaniye sayısı
constexpr double kMicrosecondsPerSecond = 1e6;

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
    return microseconds.has_value() ? std::optional<double>(*microseconds / kMicrosecondsPerSecond) : std::nullopt;
}

}  // namespace flightlog::fields
