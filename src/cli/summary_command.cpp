#include "cli/summary_command.hpp"

#include "export/json_report_writer.hpp"
#include "export/text_report_writer.hpp"

#include <ostream>
#include <utility>

namespace flightlog::cli {

namespace {

// summary komutunun yorumlanmış argümanları.
struct SummaryOptions {
    std::string logPath;  // Okunacak log
    bool json = false;    // Çıktı JSON mu olacak
};

// arguments'ı yorumlar; hatalıysa UsageError fırlatır.
SummaryOptions parseOptions(const std::vector<std::string>& arguments) {
    // Yorumlanan seçenekler
    SummaryOptions options;
    // argument: sıradaki argüman
    for (const std::string& argument : arguments) {
        if (argument == "--json") {
            options.json = true;
        } else if (isOption(argument)) {
            throw UsageError("bilinmeyen seçenek: " + argument);
        } else if (!options.logPath.empty()) {
            throw UsageError("summary tek bir log dosyası ister");
        } else {
            options.logPath = argument;
        }
    }
    if (options.logPath.empty()) {
        throw UsageError("summary bir log dosyası ister");
    }
    return options;
}

// İstenen biçimin yazıcısını kurar.
std::unique_ptr<ReportWriter> makeWriter(bool json) {
    if (json) {
        return std::make_unique<JsonReportWriter>();
    }
    return std::make_unique<TextReportWriter>();
}

}  // namespace

SummaryCommand::SummaryCommand(LogReaderFactory openLog, AnalyzerSetFactory makeAnalyzers)
    : openLog_(std::move(openLog)), makeAnalyzers_(std::move(makeAnalyzers)) {}

std::string SummaryCommand::name() const {
    return "summary";
}

std::string SummaryCommand::usage() const {
    return "flightlog summary <log> [--json]\n      Süre, irtifa, hız, mesafe, batarya, mod ve hataları özetler.";
}

int SummaryCommand::run(const std::vector<std::string>& arguments, CommandStreams streams) {
    // Yorumlanan argümanlar
    const SummaryOptions options = parseOptions(arguments);
    // Açılan log
    const std::unique_ptr<LogReader> reader = openLog_(options.logPath);
    // Bu log için kurulan analizler
    const std::vector<std::unique_ptr<Analyzer>> analyzers = makeAnalyzers_();
    // Aynı analizlerin, mesaj dağıtımında kullanılan görünümü
    std::vector<MessageConsumer*> consumers;
    // analyzer: sıradaki analiz
    for (const std::unique_ptr<Analyzer>& analyzer : analyzers) {
        consumers.push_back(analyzer.get());
    }
    streamLog(*reader, consumers, streams.error);
    // Analizlerin doldurduğu özet
    SummaryReport report;
    for (const std::unique_ptr<Analyzer>& analyzer : analyzers) {
        analyzer->contribute(report);
    }
    makeWriter(options.json)->write(report, streams.output);
    return kExitSuccess;
}

}  // namespace flightlog::cli
