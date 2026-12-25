// Komut satırını testlerde süreç başlatmadan çalıştırır.
#pragma once

#include "cli/application.hpp"

#include "support/log_builder.hpp"

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace flightlog::testing {

// Bir komutun çalışmasından çıkanlar.
struct CommandResult {
    int exitCode;        // Çıkış kodu
    std::string output;  // Standart çıktıya yazılanlar
    std::string error;   // Standart hataya yazılanlar
};

// flightlog'u verilen argümanlarla çalıştırır (program adı hariç).
inline CommandResult runFlightlog(const std::vector<std::string>& arguments) {
    // Standart çıktının ve hatanın yerine geçen tamponlar
    std::ostringstream output;
    std::ostringstream error;
    // Komutun çıkış kodu
    const int exitCode = cli::runApplication(arguments, cli::CommandStreams{output, error});
    return {exitCode, output.str(), error.str()};
}

// Test bitince silinen geçici klasör.
class TemporaryDirectory {
public:
    // name: klasörün hangi teste ait olduğunu gösteren ad. Sona eklenen rastgele sayı,
    // aynı anda çalışan iki test sürecinin çakışmasını önler.
    explicit TemporaryDirectory(const std::string& name)
        : path_(std::filesystem::temp_directory_path() /
                ("flightlog_" + name + "_" + std::to_string(std::random_device{}()))) {
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::filesystem::remove_all(path_); }
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    // Klasördeki fileName dosyasının tam yolunu döndürür.
    std::string file(const std::string& fileName) const { return (path_ / fileName).string(); }

    // bytes'ı fileName dosyasına yazar ve tam yolunu döndürür.
    std::string write(const std::string& fileName, const Bytes& bytes) const {
        // Yazılan dosya
        std::ofstream stream(file(fileName), std::ios::binary);
        stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return file(fileName);
    }

private:
    std::filesystem::path path_;  // Klasörün yolu
};

// filePath dosyasının tüm içeriğini döndürür.
inline std::string readFile(const std::string& filePath) {
    // Okunan dosya
    std::ifstream stream(filePath, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

// İki MODE mesajı ve iki BAT mesajı olan küçük, sağlam bir log döndürür.
inline Bytes sampleLog() {
    // Kurulan log
    LogBuilder builder;
    builder.addFormat(150, "MODE", "QMBB", "TimeUS,Mode,ModeNum,Rsn", 14);
    builder.addFormat(151, "BAT", "QBc", "TimeUS,Inst,Volt", 14);
    builder.addMessage(150, concat({toBytes(std::uint64_t{1000}), {4, 4, 1}}));
    builder.addMessage(151, concat({toBytes(std::uint64_t{1500}), {0}, toBytes(std::int16_t{1234})}));
    builder.addMessage(150, concat({toBytes(std::uint64_t{2000}), {6, 6, 1}}));
    builder.addMessage(151, concat({toBytes(std::uint64_t{2500}), {0}, toBytes(std::int16_t{1200})}));
    return builder.build();
}

}  // namespace flightlog::testing
