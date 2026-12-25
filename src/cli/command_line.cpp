#include "cli/command_line.hpp"

#include <ostream>
#include <utility>

namespace flightlog::cli {

CommandLine::CommandLine(std::string version) : version_(std::move(version)) {}

void CommandLine::add(std::unique_ptr<Command> command) {
    commands_.push_back(std::move(command));
}

int CommandLine::run(const std::vector<std::string>& arguments, CommandStreams streams) {
    if (!arguments.empty() && (arguments.front() == "--help" || arguments.front() == "-h")) {
        printUsage(streams.output);
        return kExitSuccess;
    }
    if (!arguments.empty() && arguments.front() == "--version") {
        streams.output << "flightlog " << version_ << '\n';
        return kExitSuccess;
    }
    try {
        if (arguments.empty()) {
            throw UsageError("komut verilmedi");
        }
        // Çalıştırılacak komut
        Command* const command = find(arguments.front());
        if (command == nullptr) {
            throw UsageError("bilinmeyen komut: " + arguments.front());
        }
        // Komutun çıkış kodu
        const int exitCode = command->run({arguments.begin() + 1, arguments.end()}, streams);
        streams.output.flush();
        if (!streams.output) {
            throw std::runtime_error("çıktı yazılamadı: standart çıktı");
        }
        return exitCode;
    } catch (const UsageError& usageError) {
        streams.error << "hata: " << usageError.what() << "\n\n";
        printUsage(streams.error);
        return kExitUsageError;
    } catch (const std::exception& runtimeError) {
        streams.error << "hata: " << runtimeError.what() << '\n';
        return kExitRuntimeError;
    }
}

Command* CommandLine::find(const std::string& commandName) const {
    // command: kayıtlı komutlardan biri
    for (const std::unique_ptr<Command>& command : commands_) {
        if (command->name() == commandName) {
            return command.get();
        }
    }
    return nullptr;
}

void CommandLine::printUsage(std::ostream& output) const {
    output << "ArduPilot DataFlash (.bin) uçuş loglarını okur.\n\nKullanım:\n";
    // command: kayıtlı komutlardan biri
    for (const std::unique_ptr<Command>& command : commands_) {
        output << "  " << command->usage() << '\n';
    }
    output << "  flightlog --help | --version\n";
}

}  // namespace flightlog::cli
