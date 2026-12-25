// "flightlog export": seçilen mesaj tipini CSV'ye döker.
#pragma once

#include "cli/command.hpp"
#include "cli/log_session.hpp"

namespace flightlog::cli {

// Tek bir mesaj tipini dosyaya veya standart çıktıya CSV olarak yazan komut.
class ExportCommand : public Command {
public:
    // openLog: logu açan fonksiyon
    explicit ExportCommand(LogReaderFactory openLog);

    // Komut satırında yazılan adı döndürür.
    std::string name() const override;
    // Yardımda gösterilen kullanım satırını döndürür.
    std::string usage() const override;
    // Argümanları yorumlar ve komutu çalıştırır.
    int run(const std::vector<std::string>& arguments, CommandStreams streams) override;

private:
    LogReaderFactory openLog_;  // Logu açan fonksiyon
};

}  // namespace flightlog::cli
