#include "cli/log_session.hpp"

#include <ostream>
#include <stdexcept>

namespace flightlog::cli {

namespace {

// Okuma sırasında karşılaşılan sorunları error'a yazar.
void printWarnings(const ReadStatistics& statistics, std::ostream& error) {
    if (statistics.skippedBytes > 0) {
        error << "uyarı: " << statistics.skippedBytes << " bayt atlandı (bozuk veya tanınmayan veri)\n";
    }
    if (statistics.undecodedMessages > 0) {
        error << "uyarı: " << statistics.undecodedMessages << " mesaj çözülemedi (tutarsız FMT tanımı)\n";
    }
    if (statistics.truncated) {
        error << "uyarı: log bir mesajın ortasında bitiyor\n";
    }
}

}  // namespace

void streamLog(LogReader& reader, const std::vector<MessageConsumer*>& consumers, std::ostream& error) {
    // Sıradaki mesaj
    Message message;
    while (reader.next(message)) {
        // consumer: mesajı alacak tüketici
        for (MessageConsumer* const consumer : consumers) {
            consumer->onMessage(message);
        }
    }
    if (reader.statistics().messageCount == 0) {
        throw std::runtime_error("geçerli DataFlash mesajı bulunamadı");
    }
    printWarnings(reader.statistics(), error);
}

}  // namespace flightlog::cli
