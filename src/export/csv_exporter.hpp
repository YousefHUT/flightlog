// Tek bir mesaj tipini CSV'ye döker.
#pragma once

#include "flightlog/message_consumer.hpp"

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace flightlog {

// Çıktı akışını ilk kez gerektiğinde açan fonksiyon.
using OutputOpener = std::function<std::ostream&()>;

// messageName tipindeki mesajları satır satır yazan tüketici; diğer tipleri yok sayar.
class CsvExporter : public MessageConsumer {
public:
    // messageName: dökülecek mesaj tipi, örneğin "GPS"
    // openOutput: ilk satır gelince bir kez çağrılır; mesaj yoksa çıktı hiç açılmaz
    CsvExporter(std::string messageName, OutputOpener openOutput);

    // Aynı tipin alanları log içinde değişirse std::runtime_error fırlatır.
    void onMessage(const Message& message) override;

    // Şimdiye kadar yazılan veri satırı sayısını döndürür (başlık hariç).
    std::uint64_t rowCount() const;

private:
    // cells'i tek CSV satırı olarak yazar.
    void writeRow(const std::vector<std::string>& cells);

    std::string messageName_;              // Dökülen mesaj tipi
    OutputOpener openOutput_;              // Çıktıyı açan fonksiyon
    std::ostream* output_ = nullptr;       // Açılmış çıktı; ilk satıra kadar nullptr
    std::vector<std::string> fieldNames_;  // Başlıkta yazılan alan adları
    std::uint64_t rowCount_ = 0;           // Yazılan veri satırı sayısı
};

}  // namespace flightlog
