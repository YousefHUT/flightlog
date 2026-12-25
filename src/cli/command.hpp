// Alt komutların ortak arayüzü.
#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

namespace flightlog::cli {

// Komutların kullandığı çıkış kodları.
constexpr int kExitSuccess = 0;       // Komut başarıyla bitti
constexpr int kExitRuntimeError = 1;  // Dosya veya log sorunu
constexpr int kExitUsageError = 2;    // Yanlış argüman

// Komutun yazdığı akışlar; testler bunların yerine bellek tamponu verir.
struct CommandStreams {
    std::ostream& output;  // Sonuçlar
    std::ostream& error;   // Uyarılar ve hatalar
};

// Komutun yanlış argümanla çağrıldığını bildirir; CommandLine bunu kullanım hatasına çevirir.
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// flightlog'un tek bir alt komutu.
class Command {
public:
    virtual ~Command() = default;

    // Komut satırında yazılan adı döndürür, örneğin "info".
    virtual std::string name() const = 0;

    // Yardımda gösterilen kullanım satırını ve kısa açıklamayı döndürür.
    virtual std::string usage() const = 0;

    // Komutu çalıştırır ve çıkış kodunu döndürür. arguments komut adını içermez.
    // Yanlış argümanda UsageError, çalışma hatasında std::exception türevi fırlatır.
    virtual int run(const std::vector<std::string>& arguments, CommandStreams streams) = 0;
};

// argument bir seçenekse ("-" ile başlıyorsa) true döndürür.
inline bool isOption(const std::string& argument) {
    return argument.size() > 1 && argument.front() == '-';
}

}  // namespace flightlog::cli
