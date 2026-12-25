// Özette çalışan analizlerin listesi. Yeni bir analiz yalnızca buraya eklenir.
#pragma once

#include "flightlog/analyzer.hpp"

#include <memory>
#include <vector>

namespace flightlog {

// Tüm analizleri, rapordaki sıralarıyla kurar.
std::vector<std::unique_ptr<Analyzer>> makeDefaultAnalyzers();

}  // namespace flightlog
