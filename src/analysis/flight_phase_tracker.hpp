// Uçuşun ne zaman sürdüğünü arm ve disarm kayıtlarından çıkarır.
#pragma once

#include "flightlog/message.hpp"

#include <optional>

namespace flightlog {

// Mesajları izleyip aracın uçuşta (arm edilmiş) olup olmadığını ve toplam uçuş süresini bulur.
//
// ArduPilot varsayılan ayarda logu arm ile açar ve ilk arm mesajını loga yazamaz. Bu yüzden arm bilgisi
// görülene kadarki kayıt "belki uçuş" sayılır: ilk bilgi disarm ise uçuştur, arm ise yerde geçen süredir.
class FlightPhaseTracker {
public:
    // Mesajı inceler. Şimdiye kadarki kaydın uçuş olmadığı anlaşılırsa true döndürür.
    bool observe(const Message& message);

    // Son görülen mesaj uçuş sırasında (ya da arm bilgisi henüz yokken) kaydedildiyse true döndürür.
    bool mayBeFlying() const;

    // Toplam uçuş süresini saniye olarak döndürür; logda arm bilgisi yoksa boştur.
    std::optional<double> flightSeconds() const;

private:
    // Uçuşun o anki durumu.
    enum class Phase {
        Unknown,   // Henüz arm bilgisi görülmedi
        Armed,     // Motorlar arm edilmiş
        Disarmed,  // Motorlar kapalı
    };

    // time anında kaydın susup yeniden başladığı anlaşılırsa önceki kaydı bırakır ve true döndürür.
    bool restartAfterGap(double time);

    Phase phase_ = Phase::Unknown;     // Şu anki durum
    std::optional<double> startTime_;  // Süren (veya olası) uçuşun başladığı an (s)
    double lastTime_ = 0.0;            // Logda görülen en son an (s)
    double completedSeconds_ = 0.0;    // Biten uçuşların toplam süresi (s)
};

}  // namespace flightlog
