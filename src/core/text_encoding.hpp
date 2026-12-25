// Loglardaki metinlerin karakter kodlamasını düzenler.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace flightlog {

// text geçerli UTF-8 ise true döndürür.
bool isValidUtf8(std::string_view text);

// Geçerli UTF-8 metni aynen döndürür; değilse metni Latin-1 kabul edip UTF-8'e çevirir.
std::string toUtf8(std::string_view text);

// text'teki denetim karakterlerini '?' ile değiştirir; bozuk bir log terminale komut gönderemez.
std::string toPrintable(std::string text);

// UTF-8 metindeki karakter (kod noktası) sayısını döndürür; Türkçe harfler tek sayılır.
std::size_t characterCount(std::string_view text);

}  // namespace flightlog
