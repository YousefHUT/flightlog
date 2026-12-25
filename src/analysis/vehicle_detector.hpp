// Logun hangi tür araçtan geldiğini bulur.
#pragma once

#include "flightlog/message.hpp"

namespace flightlog {

// Mod numaralarının anlamını belirleyen araç türleri.
enum class VehicleType {
    Unknown,  // Logda araç bilgisi görülmedi
    Copter,   // Çok pervaneli
    Plane,    // Sabit kanat ve dikey kalkan uçak
    Rover,    // Kara aracı ve tekne
};

// Açılış metnini ("ArduCopter V4.7.3") ya da yazılım türü parametresini izleyerek araç türünü öğrenir.
class VehicleDetector {
public:
    // Mesajı inceler; ilk bulunan tür kalıcıdır.
    void observe(const Message& message);

    // Şimdiye kadar bulunan türü döndürür.
    VehicleType vehicleType() const;

private:
    // MSG mesajındaki açılış metnine bakar; tanınmıyorsa Unknown döndürür.
    static VehicleType fromBanner(const Message& message);

    // PARM mesajındaki SYSID_SW_TYPE değerine bakar; tanınmıyorsa Unknown döndürür.
    static VehicleType fromParameter(const Message& message);

    VehicleType vehicleType_ = VehicleType::Unknown;  // Bulunan tür
};

}  // namespace flightlog
