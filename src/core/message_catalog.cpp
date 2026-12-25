#include "core/message_catalog.hpp"

namespace flightlog {

void MessageCatalog::onMessage(const Message& message) {
    // Mesaj tipinin kaydı; ilk kez görülüyorsa boş olarak oluşur
    CatalogEntry& entry = entries_[message.name()];
    if (entry.messageCount == 0) {
        entry.fieldNames = message.schema().fieldNames;
    }
    ++entry.messageCount;
}

const std::map<std::string, CatalogEntry>& MessageCatalog::entries() const {
    return entries_;
}

}  // namespace flightlog
