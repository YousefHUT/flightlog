// Logda hangi mesaj tipinden kaç tane olduğunu sayar.
#pragma once

#include "flightlog/message_consumer.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace flightlog {

// Bir mesaj tipinin sayımı.
struct CatalogEntry {
    std::uint64_t messageCount = 0;       // Bu tipten okunan mesaj sayısı
    std::vector<std::string> fieldNames;  // Tipin ilk mesajındaki alan adları
};

// Gördüğü her mesajı tipine göre sayan tüketici.
class MessageCatalog : public MessageConsumer {
public:
    // Mesajı inceler; ilgisiz mesaj tiplerini yok sayar.
    void onMessage(const Message& message) override;

    // Mesaj adına göre sıralı sayımları döndürür.
    const std::map<std::string, CatalogEntry>& entries() const;

private:
    std::map<std::string, CatalogEntry> entries_;  // Mesaj adı → sayım
};

}  // namespace flightlog
