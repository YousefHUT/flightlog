// Çift GPS veya batarya bulunan loglarda tek sensörü seçer.
#pragma once

#include "flightlog/message.hpp"

#include <optional>

namespace flightlog {

// İlk gördüğü sensöre kilitlenir ve diğerlerinin mesajlarını eler. Her mesaj tipi için ayrı nesne kullanılır.
class PrimaryInstanceFilter {
public:
    // message seçilen sensörden geliyorsa ya da mesajda sensör numarası yoksa true döndürür.
    bool accepts(const Message& message);

private:
    std::optional<double> primaryInstance_;  // Seçilen sensörün numarası; ilk mesaja kadar boş
};

}  // namespace flightlog
