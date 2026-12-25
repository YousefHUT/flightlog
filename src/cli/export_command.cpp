#include "cli/export_command.hpp"

#include "export/csv_exporter.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace flightlog::cli {

namespace {

// export komutunun yorumlanmış argümanları.
struct ExportOptions {
    std::string logPath;                    // Okunacak log
    std::string messageName;                // Dökülecek mesaj tipi
    std::optional<std::string> outputPath;  // Yazılacak dosya; boşsa standart çıktı
};

// arguments'ı yorumlar; hatalıysa UsageError fırlatır.
ExportOptions parseOptions(const std::vector<std::string>& arguments) {
    // Yorumlanan seçenekler
    ExportOptions options;
    // Seçenek olmayan argümanlar: log yolu ve mesaj tipi
    std::vector<std::string> positionals;
    // index: yorumlanan argümanın sırası
    for (std::size_t index = 0; index < arguments.size(); ++index) {
        if (arguments[index] == "-o") {
            if (index + 1 == arguments.size()) {
                throw UsageError("-o bir dosya adı ister");
            }
            options.outputPath = arguments[++index];
        } else if (isOption(arguments[index])) {
            throw UsageError("bilinmeyen seçenek: " + arguments[index]);
        } else {
            positionals.push_back(arguments[index]);
        }
    }
    if (positionals.size() != 2) {
        throw UsageError("export bir log dosyası ve bir mesaj tipi ister");
    }
    options.logPath = positionals[0];
    options.messageName = positionals[1];
    return options;
}

// Çıktı yolu logun kendisini gösteriyorsa hata fırlatır; bağları ve göreli yolları da çözer.
void ensureOutputIsNotLog(const ExportOptions& options) {
    // Yollardan biri yoksa dolar; o durumda aynı dosya olamazlar
    std::error_code comparisonError;
    if (options.outputPath.has_value() &&
        std::filesystem::equivalent(options.logPath, *options.outputPath, comparisonError)) {
        throw std::runtime_error("çıktı, log dosyasının kendisi olamaz: " + *options.outputPath);
    }
}

}  // namespace

ExportCommand::ExportCommand(LogReaderFactory openLog) : openLog_(std::move(openLog)) {}

std::string ExportCommand::name() const {
    return "export";
}

std::string ExportCommand::usage() const {
    return "flightlog export <log> <TİP> [-o dosya.csv]\n      Seçilen mesaj tipini CSV'ye döker, örneğin GPS.";
}

int ExportCommand::run(const std::vector<std::string>& arguments, CommandStreams streams) {
    // Yorumlanan argümanlar
    const ExportOptions options = parseOptions(arguments);
    ensureOutputIsNotLog(options);
    // Açılan log
    const std::unique_ptr<LogReader> reader = openLog_(options.logPath);
    // -o verildiyse yazılan dosya
    std::ofstream outputFile;
    // CSV'nin gittiği akış
    std::ostream& output = options.outputPath.has_value() ? outputFile : streams.output;
    // Seçilen tipi CSV'ye döken tüketici; dosya ancak ilk satır gelince oluşturulur
    CsvExporter exporter(options.messageName, [&]() -> std::ostream& {
        if (options.outputPath.has_value()) {
            outputFile.open(*options.outputPath, std::ios::binary);
            if (!outputFile) {
                throw std::runtime_error("çıktı dosyası açılamadı: " + *options.outputPath);
            }
        }
        return output;
    });
    streamLog(*reader, {&exporter}, streams.error);
    if (exporter.rowCount() == 0) {
        throw std::runtime_error("logda " + options.messageName +
                                 " mesajı yok; tipleri görmek için: flightlog info " + options.logPath);
    }
    // Standart çıktıyı CommandLine denetler
    outputFile.flush();
    if (options.outputPath.has_value() && !outputFile) {
        throw std::runtime_error("çıktı yazılamadı: " + *options.outputPath);
    }
    return kExitSuccess;
}

}  // namespace flightlog::cli
