// Her log formatının uyduğu okuyucu arayüzü. Yeni format eklemek yeni bir LogReader yazmaktır.
#pragma once

#include "flightlog/message.hpp"

#include <cstdint>

namespace flightlog {

// Okuma sırasında tutulan sayaçlar.
struct ReadStatistics {
    std::uint64_t messageCount = 0;       // Başarıyla çözülen mesaj sayısı
    std::uint64_t skippedBytes = 0;       // Hiçbir mesaja ait olmadığı için atlanan bayt sayısı
    std::uint64_t undecodedMessages = 0;  // Düzeni tutarsız olduğu için çözülemeyen mesaj sayısı
    bool truncated = false;               // Log bir mesajın ortasında mı bitti
};

// Logu baştan sona, mesaj mesaj okur.
class LogReader {
public:
    virtual ~LogReader() = default;

    // Sıradaki mesajı message'a yazar; log bittiyse false döndürür.
    // Bozuk veri hata değildir: atlanır ve statistics() içinde sayılır.
    virtual bool next(Message& message) = 0;

    // Şu ana kadarki sayaçları döndürür.
    virtual ReadStatistics statistics() const = 0;
};

}  // namespace flightlog
