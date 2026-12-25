// "flightlog info": logdaki mesaj tiplerini listeler.
#pragma once

#include "cli/command.hpp"
#include "cli/log_session.hpp"

namespace flightlog::cli {

// Mesaj tiplerini, adetlerini ve alan adlarını gösteren komut.
class InfoCommand : public Command {
public:
    // openLog: logu açan fonksiyon
    explicit InfoCommand(LogReaderFactory openLog);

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
