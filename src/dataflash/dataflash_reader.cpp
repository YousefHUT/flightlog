#include "flightlog/dataflash_reader.hpp"

#include "core/byte_cursor.hpp"
#include "dataflash/field_decoder.hpp"
#include "dataflash/format_table.hpp"

#include <utility>
#include <vector>

namespace flightlog {

namespace {

using dataflash::FormatEntry;
using dataflash::FormatTable;
using dataflash::kFormatTypeId;
using dataflash::kHeaderLength;

// Her mesajın ilk sabit baytı
constexpr std::uint8_t kFirstHeaderByte = 0xA3;
// Her mesajın ikinci sabit baytı
constexpr std::uint8_t kSecondHeaderByte = 0x95;

// body'deki baytları entry düzenine göre mesaja çevirir.
Message decodeBody(const FormatEntry& entry, const std::uint8_t* body) {
    // Çözülen alan değerleri
    std::vector<FieldValue> values;
    values.reserve(entry.typeCodes.size());
    // typeCode: sıradaki alanın tipi
    for (const char typeCode : entry.typeCodes) {
        values.push_back(dataflash::decodeField(typeCode, body));
        body += *dataflash::fieldSize(typeCode);
    }
    return Message(entry.schema, std::move(values));
}

// DataFlash logunu tek geçişte okuyan LogReader.
class DataflashReader : public LogReader {
public:
    // source: logun baytları
    explicit DataflashReader(std::unique_ptr<ByteSource> source) : cursor_(std::move(source)) {}

    // Sıradaki sağlam mesajı message'a yazar; log bittiyse false döndürür.
    bool next(Message& message) override {
        while (cursor_.ensure(kHeaderLength)) {
            // Geçerli konumdaki mesajın düzeni; burada tanınan bir mesaj başlamıyorsa nullptr
            const FormatEntry* const entry = entryAtCursor();
            if (entry == nullptr) {
                skipByte();
                continue;
            }
            if (!cursor_.ensure(kHeaderLength + entry->bodyLength)) {
                statistics_.truncated = true;
                cursor_.advance(cursor_.available());
                return false;
            }
            if (!isFollowedByHeader(kHeaderLength + entry->bodyLength) && cursor_.data()[2] != kFormatTypeId) {
                skipByte();
                continue;
            }
            if (consumeMessage(*entry, message)) {
                return true;
            }
        }
        // Sonda başlığa yetmeyen en çok iki bayt kalabilir
        statistics_.skippedBytes += cursor_.available();
        cursor_.advance(cursor_.available());
        return false;
    }

    // Okuma sayaçlarını döndürür.
    ReadStatistics statistics() const override { return statistics_; }

private:
    // Geçerli konumda tanınan bir mesajın başlığı varsa düzenini, yoksa nullptr döndürür.
    const FormatEntry* entryAtCursor() const {
        // Başlık olması beklenen üç bayt
        const std::uint8_t* const header = cursor_.data();
        if (header[0] != kFirstHeaderByte || header[1] != kSecondHeaderByte) {
            return nullptr;
        }
        return formats_.find(header[2]);
    }

    // Geçerli konumdaki messageLength baytlık mesajın hemen ardından yeni bir başlık geliyorsa ya da log
    // bitiyorsa true döndürür. Gelmiyorsa mesajın sonu bozulmuş olabilir ve değerlerine güvenilmez.
    // FMT bu denetime girmez: kaybı o tipin bütün mesajlarını okunmaz yapar, tutarlılığı ayrıca denetlenir.
    bool isFollowedByHeader(std::size_t messageLength) {
        if (!cursor_.ensure(messageLength + 2)) {
            return true;
        }
        // Mesajdan sonraki iki bayt
        const std::uint8_t* const nextBytes = cursor_.data() + messageLength;
        return nextBytes[0] == kFirstHeaderByte && nextBytes[1] == kSecondHeaderByte;
    }

    // Yeniden senkronizasyonun tek adımı: bir bayt ilerler ve atlandığını sayar.
    void skipByte() {
        cursor_.advance(1);
        ++statistics_.skippedBytes;
    }

    // Tamamı tamponda olan mesajı tüketir. Çözebilirse message'a yazıp true döndürür.
    bool consumeMessage(const FormatEntry& entry, Message& message) {
        // Mesajın tip numarası
        const std::uint8_t typeId = cursor_.data()[2];
        // Mesaj gövdesinin ilk baytı
        const std::uint8_t* const body = cursor_.data() + kHeaderLength;
        // Mesajın başlık dahil uzunluğu; registerFormat entry'yi değiştirebileceği için önceden alınır
        const std::size_t messageLength = kHeaderLength + entry.bodyLength;
        // Mesajın alanları güvenle çözülebiliyor mu
        const bool decodable = entry.decodable;
        if (decodable) {
            message = decodeBody(entry, body);
            ++statistics_.messageCount;
        } else {
            ++statistics_.undecodedMessages;
        }
        if (typeId == kFormatTypeId) {
            formats_.registerFormat(body);
        }
        cursor_.advance(messageLength);
        return decodable;
    }

    ByteCursor cursor_;          // Logdaki geçerli konum
    FormatTable formats_;        // Şimdiye kadar öğrenilen mesaj düzenleri
    ReadStatistics statistics_;  // Okuma sayaçları
};

}  // namespace

std::unique_ptr<LogReader> makeDataflashReader(std::unique_ptr<ByteSource> source) {
    return std::make_unique<DataflashReader>(std::move(source));
}

}  // namespace flightlog
