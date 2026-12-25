#include "cli/info_command.hpp"

#include "core/message_catalog.hpp"
#include "core/text_encoding.hpp"

#include <iomanip>
#include <ostream>
#include <utility>

namespace flightlog::cli {

namespace {

// Mesaj adları en çok 4 karakterdir; sütun bir boşluk payıyla ayarlanır
constexpr int kNameWidth = 6;
// Mesaj sayısı sütununun genişliği
constexpr int kCountWidth = 10;

// names'i virgülle birleştirir.
std::string joinNames(const std::vector<std::string>& names) {
    // Birleşik metin
    std::string joined;
    // name: eklenen alan adı
    for (const std::string& name : names) {
        if (!joined.empty()) {
            joined += ',';
        }
        joined += name;
    }
    return joined;
}

// Sayımları tablo olarak output'a yazar.
void printCatalog(const MessageCatalog& catalog, std::ostream& output) {
    // Bütün tiplerdeki mesajların toplamı
    std::uint64_t totalCount = 0;
    output << std::left << std::setw(kNameWidth) << "Tip" << std::right << std::setw(kCountWidth) << "Adet"
           << "  Alanlar\n";
    // name: mesaj tipi; entry: o tipin sayımı
    for (const auto& [name, entry] : catalog.entries()) {
        output << std::left << std::setw(kNameWidth) << toPrintable(name) << std::right << std::setw(kCountWidth)
               << entry.messageCount << "  " << toPrintable(joinNames(entry.fieldNames)) << '\n';
        totalCount += entry.messageCount;
    }
    output << "\nToplam: " << totalCount << " mesaj, " << catalog.entries().size() << " tip\n";
}

}  // namespace

InfoCommand::InfoCommand(LogReaderFactory openLog) : openLog_(std::move(openLog)) {}

std::string InfoCommand::name() const {
    return "info";
}

std::string InfoCommand::usage() const {
    return "flightlog info <log>\n      Mesaj tiplerini, adetlerini ve alan adlarını listeler.";
}

int InfoCommand::run(const std::vector<std::string>& arguments, CommandStreams streams) {
    if (arguments.size() != 1 || isOption(arguments.front())) {
        throw UsageError("info tek bir log dosyası ister");
    }
    // Açılan log
    const std::unique_ptr<LogReader> reader = openLog_(arguments.front());
    // Mesaj sayımı
    MessageCatalog catalog;
    streamLog(*reader, {&catalog}, streams.error);
    printCatalog(catalog, streams.output);
    return kExitSuccess;
}

}  // namespace flightlog::cli
