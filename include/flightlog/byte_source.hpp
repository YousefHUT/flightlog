// Log baytlarının geldiği yer: dosya veya bellek.
#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace flightlog {

// Baştan sona sırayla okunan bayt kaynağının arayüzü.
class ByteSource {
public:
    virtual ~ByteSource() = default;

    // destination'a en çok byteCount bayt yazar ve yazılan sayıyı döndürür; 0 verinin bittiğini gösterir.
    virtual std::size_t read(std::uint8_t* destination, std::size_t byteCount) = 0;
};

// Baytları dosyadan okur.
class FileByteSource : public ByteSource {
public:
    // filePath: okunacak dosya. Dosya açılamazsa std::runtime_error fırlatır.
    explicit FileByteSource(const std::string& filePath);

    // Okuma sırasında disk hatası olursa std::runtime_error fırlatır.
    std::size_t read(std::uint8_t* destination, std::size_t byteCount) override;

private:
    std::string filePath_;  // Hata iletilerinde gösterilen dosya yolu
    std::ifstream stream_;  // Açık dosya
};

// Baytları bellekten okur; testlerde ve hazır veride kullanılır.
class MemoryByteSource : public ByteSource {
public:
    // bytes: verilecek baytlar
    explicit MemoryByteSource(std::vector<std::uint8_t> bytes);

    // destination'a en çok byteCount bayt kopyalar; 0 verinin bittiğini gösterir.
    std::size_t read(std::uint8_t* destination, std::size_t byteCount) override;

private:
    std::vector<std::uint8_t> bytes_;  // Verilecek baytların tamamı
    std::size_t position_ = 0;         // Sıradaki baytın konumu
};

}  // namespace flightlog
