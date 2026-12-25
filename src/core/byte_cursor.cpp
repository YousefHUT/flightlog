#include "core/byte_cursor.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace flightlog {

namespace {

// Tampon boyutu: en uzun DataFlash mesajının (255 bayt) çok üstünde, az sayıda okuma yetecek kadar büyük
constexpr std::size_t kBufferSize = 64 * 1024;

}  // namespace

ByteCursor::ByteCursor(std::unique_ptr<ByteSource> source) : source_(std::move(source)), buffer_(kBufferSize) {}

bool ByteCursor::ensure(std::size_t byteCount) {
    if (byteCount > buffer_.size()) {
        throw std::length_error("istenen bayt sayısı tampondan büyük");
    }
    if (available() >= byteCount) {
        return true;
    }
    // Okunmamış baytlar başa taşınır, böylece tamponun kalanı yeni veriye açılır
    std::copy(buffer_.begin() + static_cast<std::ptrdiff_t>(begin_), buffer_.begin() + static_cast<std::ptrdiff_t>(end_),
              buffer_.begin());
    end_ -= begin_;
    begin_ = 0;
    while (end_ < byteCount) {
        // Kaynaktan bu turda gelen bayt sayısı
        const std::size_t readCount = source_->read(buffer_.data() + end_, buffer_.size() - end_);
        if (readCount == 0) {
            return false;
        }
        end_ += readCount;
    }
    return true;
}

const std::uint8_t* ByteCursor::data() const {
    return buffer_.data() + begin_;
}

void ByteCursor::advance(std::size_t byteCount) {
    begin_ += byteCount;
}

std::size_t ByteCursor::available() const {
    return end_ - begin_;
}

}  // namespace flightlog
