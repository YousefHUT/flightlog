// Argümanları doğru alt komuta yönlendirir ve hataları çıkış koduna çevirir.
#pragma once

#include "cli/command.hpp"

#include <memory>
#include <string>
#include <vector>

namespace flightlog::cli {

// Kayıtlı alt komutları tutan ve çalıştıran sınıf.
class CommandLine {
public:
    // version: --version ile gösterilecek sürüm
    explicit CommandLine(std::string version);

    // Yeni bir alt komut kaydeder.
    void add(std::unique_ptr<Command> command);

    // arguments'ı (program adı hariç) yorumlar, komutu çalıştırır ve çıkış kodunu döndürür.
    // Komutlardan gelen tüm istisnalar burada yakalanır, çıktının gerçekten yazıldığı burada denetlenir.
    int run(const std::vector<std::string>& arguments, CommandStreams streams);

private:
    // commandName adlı komutu, yoksa nullptr döndürür.
    Command* find(const std::string& commandName) const;

    // Tüm komutların kullanımını output'a yazar.
    void printUsage(std::ostream& output) const;

    std::string version_;                             // Program sürümü
    std::vector<std::unique_ptr<Command>> commands_;  // Kayıt sırasıyla alt komutlar
};

}  // namespace flightlog::cli
