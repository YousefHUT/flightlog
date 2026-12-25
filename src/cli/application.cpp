#include "cli/application.hpp"

#include "analysis/default_analyzers.hpp"
#include "cli/command_line.hpp"
#include "cli/export_command.hpp"
#include "cli/info_command.hpp"
#include "cli/summary_command.hpp"
#include "flightlog/dataflash_reader.hpp"

#include <memory>

namespace flightlog::cli {

namespace {

// filePath'teki DataFlash logunu açar. Yeni bir log formatı buradan seçilir.
std::unique_ptr<LogReader> openLogFile(const std::string& filePath) {
    return makeDataflashReader(std::make_unique<FileByteSource>(filePath));
}

}  // namespace

int runApplication(const std::vector<std::string>& arguments, CommandStreams streams) {
    // Alt komutların kayıtlı olduğu komut satırı; sürüm CMake'ten gelir
    CommandLine commandLine(FLIGHTLOG_VERSION);
    commandLine.add(std::make_unique<InfoCommand>(openLogFile));
    commandLine.add(std::make_unique<ExportCommand>(openLogFile));
    commandLine.add(std::make_unique<SummaryCommand>(openLogFile, makeDefaultAnalyzers));
    return commandLine.run(arguments, streams);
}

}  // namespace flightlog::cli
