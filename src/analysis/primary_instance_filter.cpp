#include "analysis/primary_instance_filter.hpp"

#include "analysis/field_aliases.hpp"

namespace flightlog {

bool PrimaryInstanceFilter::accepts(const Message& message) {
    // Mesajı veren sensörün numarası
    const std::optional<double> instance = fields::number(message, fields::kInstance);
    if (!instance.has_value()) {
        return true;
    }
    if (!primaryInstance_.has_value()) {
        primaryInstance_ = instance;
    }
    return primaryInstance_ == instance;
}

}  // namespace flightlog
