// Bayt kaynağının üzerinde sabit boyutlu tamponla ileri bakmayı sağlar.
#pragma once

#include "flightlog/byte_source.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace flightlog {

// Baytları tüketmeden önce görmeye izin veren imleç. Bellek kullanımı log boyutundan bağımsızdır.
class ByteCursor {
public:
    // source: baytların geldiği kaynak
    explicit ByteCursor(std::unique_ptr<ByteSource> source);

    // Tamponda en az byteCount bayt olmasını sağlar; kaynak yetmezse false döndürür.
    // byteCount tampon boyutunu (64 KiB) aşarsa std::length_error fırlatır.
    bool ensure(std::size_t byteCount);

    // Geçerli konumdaki ilk baytı gösterir; available() kadar bayt okunabilir.
    const std::uint8_t* data() const;

    // İmleci byteCount bayt ilerletir. Önkoşul: byteCount <= available()
    void advance(std::size_t byteCount);

    // Tamponda okunmayı bekleyen bayt sayısını döndürür.
    std::size_t available() const;

private:
    std::unique_ptr<ByteSource> source_;  // Baytların geldiği kaynak
    std::vector<std::uint8_t> buffer_;    // Sabit boyutlu tampon
    std::size_t begin_ = 0;               // Okunmamış ilk baytın tampondaki konumu
    std::size_t end_ = 0;                 // Dolu bölümün bittiği konum
};

}  // namespace flightlog
