// ArduPilot DataFlash (.bin) okuyucusunu kuran fonksiyon.
#pragma once

#include "flightlog/byte_source.hpp"
#include "flightlog/log_reader.hpp"

#include <memory>

namespace flightlog {

// source'tan gelen DataFlash logunu okuyan bir okuyucu kurar.
// FMT mesajları da diğer mesajlar gibi verilir.
std::unique_ptr<LogReader> makeDataflashReader(std::unique_ptr<ByteSource> source);

}  // namespace flightlog
