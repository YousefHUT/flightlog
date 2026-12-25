#include "core/text_encoding.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace flightlog {

namespace {

// Bir UTF-8 karakterinin ilk baytından öğrenilen kurallar.
struct SequenceRule {
    std::size_t length;         // Karakterin toplam bayt sayısı; 0 ise ilk bayt geçersizdir
    std::uint8_t secondMinimum;  // İkinci baytın alabileceği en küçük değer
    std::uint8_t secondMaximum;  // İkinci baytın alabileceği en büyük değer
};

// firstByte ile başlayan karakterin kurallarını döndürür. İkinci bayt sınırları,
// gereğinden uzun yazılmış karakterleri ve UTF-16 vekil kodlarını dışarıda bırakır.
SequenceRule sequenceRule(std::uint8_t firstByte) {
    if (firstByte <= 0x7F) return {1, 0x00, 0x00};
    if (firstByte >= 0xC2 && firstByte <= 0xDF) return {2, 0x80, 0xBF};
    if (firstByte == 0xE0) return {3, 0xA0, 0xBF};
    if (firstByte == 0xED) return {3, 0x80, 0x9F};
    if (firstByte >= 0xE1 && firstByte <= 0xEF) return {3, 0x80, 0xBF};
    if (firstByte == 0xF0) return {4, 0x90, 0xBF};
    if (firstByte >= 0xF1 && firstByte <= 0xF3) return {4, 0x80, 0xBF};
    if (firstByte == 0xF4) return {4, 0x80, 0x8F};
    return {0, 0x00, 0x00};
}

}  // namespace

bool isValidUtf8(std::string_view text) {
    // Sıradaki karakterin başladığı konum
    std::size_t position = 0;
    while (position < text.size()) {
        // Sıradaki karakterin uzunluk ve sınır kuralları
        const SequenceRule rule = sequenceRule(static_cast<std::uint8_t>(text[position]));
        if (rule.length == 0 || position + rule.length > text.size()) {
            return false;
        }
        // offset: karakterin içindeki devam baytının sırası
        for (std::size_t offset = 1; offset < rule.length; ++offset) {
            // Denetlenen devam baytı
            const auto continuationByte = static_cast<std::uint8_t>(text[position + offset]);
            // İkinci baytın sınırları özeldir, sonrakiler her zaman 0x80-0xBF arasındadır
            const std::uint8_t minimum = offset == 1 ? rule.secondMinimum : 0x80;
            const std::uint8_t maximum = offset == 1 ? rule.secondMaximum : 0xBF;
            if (continuationByte < minimum || continuationByte > maximum) {
                return false;
            }
        }
        position += rule.length;
    }
    return true;
}

std::string toUtf8(std::string_view text) {
    if (isValidUtf8(text)) {
        return std::string(text);
    }
    // UTF-8'e çevrilen metin
    std::string converted;
    // character: Latin-1 metnin sıradaki baytı; kod noktası baytın kendisidir
    for (const char character : text) {
        // Baytın işaretsiz değeri
        const auto codePoint = static_cast<std::uint8_t>(character);
        if (codePoint < 0x80) {
            converted.push_back(character);
        } else {
            converted.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            converted.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }
    return converted;
}

std::string toPrintable(std::string text) {
    // byte: metnin sıradaki baytı; 0x20'nin altı ve 0x7F denetim karakteridir
    std::replace_if(
        text.begin(), text.end(), [](char byte) { return static_cast<std::uint8_t>(byte) < 0x20 || byte == 0x7F; }, '?');
    return text;
}

std::size_t characterCount(std::string_view text) {
    // byte: metnin sıradaki baytı. Devam baytları (10xxxxxx) yeni karakter başlatmaz.
    return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char byte) {
        return (static_cast<std::uint8_t>(byte) & 0xC0) != 0x80;
    }));
}

}  // namespace flightlog
