// Konumu güvenilir GPS mesajlarını seçer; hız, mesafe ve uydu analizleri bunu paylaşır.
#pragma once

#include "analysis/primary_instance_filter.hpp"
#include "flightlog/message.hpp"

namespace flightlog {

// Yalnızca, 3B kilide ilk ulaşan GPS'in kilitli mesajlarını kabul eden süzgeç.
class GpsFixFilter {
public:
    // message, seçilen GPS'ten gelen 3B kilitli bir GPS mesajıysa true döndürür.
    bool accepts(const Message& message);

private:
    PrimaryInstanceFilter instanceFilter_;  // Çift GPS varsa ilkini seçer
};

}  // namespace flightlog
