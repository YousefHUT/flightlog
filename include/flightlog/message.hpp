// Log formatından bağımsız mesaj tipleri. Analizler ve dışa aktarıcılar yalnızca bunları görür.
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace flightlog {

// Tek bir alanın çözülmüş değeri: işaretli/işaretsiz tam sayı, ondalıklı sayı, metin veya kısa tam sayı dizisi.
using FieldValue = std::variant<std::int64_t, std::uint64_t, double, std::string, std::vector<std::int16_t>>;

// Bir mesaj tipinin adını ve alanlarının sırasını tanımlar; aynı tipteki mesajlar bunu paylaşır.
struct MessageSchema {
    std::string name;                     // Mesaj tipinin adı, örneğin "GPS"
    std::vector<std::string> fieldNames;  // Alan adları, logdaki sırayla
};

// Logdan okunmuş tek bir mesaj.
class Message {
public:
    // Adsız ve alansız mesaj kurar; LogReader::next bunun üzerine yazar.
    Message();

    // schema: mesajın tipi; values: şemadaki alanlarla aynı sırada değerler.
    // Değer sayısı alan sayısından farklıysa std::invalid_argument fırlatır.
    Message(std::shared_ptr<const MessageSchema> schema, std::vector<FieldValue> values);

    // Mesaj tipinin şemasını döndürür.
    const MessageSchema& schema() const;

    // Mesaj tipinin adını döndürür.
    const std::string& name() const;

    // Tüm değerleri şemadaki sırayla döndürür.
    const std::vector<FieldValue>& values() const;

    // fieldName adlı alanın değerini, alan yoksa nullptr döndürür.
    const FieldValue* find(std::string_view fieldName) const;

    // fieldName adlı alanı sayı olarak döndürür; alan yoksa ya da sayı değilse boştur.
    std::optional<double> number(std::string_view fieldName) const;

    // fieldName adlı alanı metin olarak döndürür; alan yoksa ya da metin değilse boştur.
    std::optional<std::string> text(std::string_view fieldName) const;

private:
    std::shared_ptr<const MessageSchema> schema_;  // Aynı tipteki mesajlarla paylaşılan şema; hiçbir zaman boş değildir
    std::vector<FieldValue> values_;               // Alan değerleri, şemadaki sırayla
};

}  // namespace flightlog
