#include "analysis/flight_phase_tracker.hpp"

#include "analysis/field_aliases.hpp"

#include <algorithm>

namespace flightlog {

namespace {

// Kayıt açıkken saniyede onlarca mesaj yazılır; bundan uzun sessizlik (s) kaydın kapandığını gösterir
constexpr double kRecordingGapSeconds = 2.0;
// EV mesajındaki arm ve disarm olaylarının numaraları (ArduPilot LogEvent)
constexpr double kArmedEvent = 10.0;
constexpr double kDisarmedEvent = 11.0;

// Mesaj motorların arm edildiğini bildiriyorsa true, disarm edildiğini bildiriyorsa false, ilgisizse boş döndürür.
// ARM mesajı Copter 4.0 ve öncesinde yazılmaz; orada aynı bilgi EV olaylarındadır.
std::optional<bool> armedState(const Message& message) {
    if (message.name() == "ARM") {
        // 1 arm, 0 disarm
        const std::optional<double> state = fields::number(message, fields::kArmState);
        return state.has_value() ? std::optional<bool>(*state != 0.0) : std::nullopt;
    }
    if (message.name() == "EV") {
        // Olayın numarası
        const std::optional<double> eventId = fields::number(message, fields::kEventId);
        if (eventId == kArmedEvent || eventId == kDisarmedEvent) {
            return eventId == kArmedEvent;
        }
    }
    return std::nullopt;
}

}  // namespace

bool FlightPhaseTracker::observe(const Message& message) {
    // Mesajın zamanı; FMT gibi zamansız mesajlar durumu etkilemez
    const std::optional<double> time = fields::seconds(message);
    if (!time.has_value()) {
        return false;
    }
    // Reddedilen bir arm denemesinin kaydı bitip yenisi mi başladı
    const bool restarted = phase_ == Phase::Unknown && restartAfterGap(*time);
    lastTime_ = std::max(lastTime_, *time);
    // Mesajın bildirdiği arm durumu; ilgisiz mesajda boş
    const std::optional<bool> armed = armedState(message);
    if (!armed.has_value()) {
        return restarted;
    }
    // Arm bilgisi ilk kez geliyorsa ve arm ise önceki kayıt yerde geçmiştir
    const bool earlierWasGround = phase_ == Phase::Unknown && *armed;
    if (*armed && phase_ != Phase::Armed) {
        startTime_ = time;
        phase_ = Phase::Armed;
    } else if (!*armed && phase_ != Phase::Disarmed) {
        completedSeconds_ += std::max(0.0, *time - *startTime_);
        phase_ = Phase::Disarmed;
    }
    return restarted || earlierWasGround;
}

bool FlightPhaseTracker::mayBeFlying() const {
    return phase_ != Phase::Disarmed;
}

std::optional<double> FlightPhaseTracker::flightSeconds() const {
    switch (phase_) {
        case Phase::Unknown: return std::nullopt;
        case Phase::Armed: return completedSeconds_ + (lastTime_ - *startTime_);
        case Phase::Disarmed: break;
    }
    return completedSeconds_;
}

bool FlightPhaseTracker::restartAfterGap(double time) {
    if (!startTime_.has_value()) {
        startTime_ = time;
        return false;
    }
    if (time - lastTime_ <= kRecordingGapSeconds) {
        return false;
    }
    startTime_ = time;
    return true;
}

}  // namespace flightlog
