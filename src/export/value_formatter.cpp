#include "export/value_formatter.hpp"

#include <array>
#include <charconv>

namespace flightlog {

namespace {

// Değer tipine göre doğru metin biçimini seçen ziyaretçi.
struct ValueFormatter {
    // İşaretli tam sayıyı yazar.
    std::string operator()(std::int64_t number) const { return std::to_string(number); }
    // İşaretsiz tam sayıyı yazar.
    std::string operator()(std::uint64_t number) const { return std::to_string(number); }
    // Ondalıklı sayıyı kayıpsız yazar.
    std::string operator()(double number) const { return formatNumber(number); }
    // Metni olduğu gibi döndürür.
    std::string operator()(const std::string& text) const { return text; }
    // Diziyi boşlukla ayırarak yazar.
    std::string operator()(const std::vector<std::int16_t>& elements) const {
        // Boşlukla birleştirilen elemanlar
        std::string joined;
        // element: dizinin sıradaki elemanı
        for (const std::int16_t element : elements) {
            if (!joined.empty()) {
                joined += ' ';
            }
            joined += std::to_string(element);
        }
        return joined;
    }
};

}  // namespace

std::string formatNumber(double number) {
    // En uzun double gösterimi 24 karakterdir
    std::array<char, 32> buffer{};
    // Yazımın bittiği yer ve hata durumu
    const std::to_chars_result result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), number);
    return std::string(buffer.data(), result.ptr);
}

std::string formatValue(const FieldValue& value) {
    return std::visit(ValueFormatter{}, value);
}

}  // namespace flightlog
