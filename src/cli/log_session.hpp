// Bir logu açma ve mesajlarını tüketicilere dağıtma işi; bütün komutlar bunu kullanır.
#pragma once

#include "flightlog/log_reader.hpp"
#include "flightlog/message_consumer.hpp"

#include <functional>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace flightlog::cli {

// Dosya yolundan okuyucu kuran fonksiyon. Komutlar log formatını bu sayede bilmez.
using LogReaderFactory = std::function<std::unique_ptr<LogReader>(const std::string& filePath)>;

// reader'daki her mesajı consumers'taki tüketicilere sırayla verir.
// Atlanan bayt, çözülemeyen mesaj ve yarım log uyarılarını error'a yazar.
// Logda hiç mesaj yoksa std::runtime_error fırlatır.
void streamLog(LogReader& reader, const std::vector<MessageConsumer*>& consumers, std::ostream& error);

}  // namespace flightlog::cli
