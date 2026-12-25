// "flightlog summary": uçuşun özetini çıkarır.
#pragma once

#include "cli/command.hpp"
#include "cli/log_session.hpp"
#include "flightlog/analyzer.hpp"

#include <functional>
#include <memory>
#include <vector>

namespace flightlog::cli {

// Her çalıştırmada yeni bir analiz takımı kuran fonksiyon
using AnalyzerSetFactory = std::function<std::vector<std::unique_ptr<Analyzer>>()>;

// Analizleri tek geçişte çalıştırıp raporu metin veya JSON olarak yazan komut.
class SummaryCommand : public Command {
public:
    // openLog: logu açan fonksiyon; makeAnalyzers: çalıştırılacak analizleri kuran fonksiyon
    SummaryCommand(LogReaderFactory openLog, AnalyzerSetFactory makeAnalyzers);

    // Komut satırında yazılan adı döndürür.
    std::string name() const override;
    // Yardımda gösterilen kullanım satırını döndürür.
    std::string usage() const override;
    // Argümanları yorumlar ve komutu çalıştırır.
    int run(const std::vector<std::string>& arguments, CommandStreams streams) override;

private:
    LogReaderFactory openLog_;          // Logu açan fonksiyon
    AnalyzerSetFactory makeAnalyzers_;  // Analizleri kuran fonksiyon
};

}  // namespace flightlog::cli
