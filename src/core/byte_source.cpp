#include "flightlog/byte_source.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace flightlog {

FileByteSource::FileByteSource(const std::string& filePath) : filePath_(filePath) {
    // Dizin denetiminin hatası; dosya yoksa aşağıdaki açma denetimi yakalar
    std::error_code directoryError;
    // Linux'ta dizinler de açılabildiği için ayrıca denetlenir
    if (std::filesystem::is_directory(filePath, directoryError)) {
        throw std::runtime_error("dosya değil, klasör: " + filePath);
    }
    stream_.open(filePath, std::ios::binary);
    if (!stream_) {
        throw std::runtime_error("dosya açılamadı: " + filePath);
    }
}

std::size_t FileByteSource::read(std::uint8_t* destination, std::size_t byteCount) {
    stream_.read(reinterpret_cast<char*>(destination), static_cast<std::streamsize>(byteCount));
    if (stream_.bad()) {
        throw std::runtime_error("dosya okunurken hata oluştu: " + filePath_);
    }
    return static_cast<std::size_t>(stream_.gcount());
}

MemoryByteSource::MemoryByteSource(std::vector<std::uint8_t> bytes) : bytes_(std::move(bytes)) {}

std::size_t MemoryByteSource::read(std::uint8_t* destination, std::size_t byteCount) {
    // Bu çağrıda kopyalanacak bayt sayısı
    const std::size_t copiedCount = std::min(byteCount, bytes_.size() - position_);
    std::copy_n(bytes_.data() + position_, copiedCount, destination);
    position_ += copiedCount;
    return copiedCount;
}

}  // namespace flightlog
