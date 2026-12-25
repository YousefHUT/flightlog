#include "analysis/default_analyzers.hpp"

#include "analysis/altitude_analyzer.hpp"
#include "analysis/battery_analyzer.hpp"
#include "analysis/distance_analyzer.hpp"
#include "analysis/duration_analyzer.hpp"
#include "analysis/error_analyzer.hpp"
#include "analysis/mode_analyzer.hpp"
#include "analysis/satellite_analyzer.hpp"
#include "analysis/speed_analyzer.hpp"
#include "analysis/vehicle_analyzer.hpp"

namespace flightlog {

std::vector<std::unique_ptr<Analyzer>> makeDefaultAnalyzers() {
    // Kurulan analizler; sıra, rapordaki sıradır
    std::vector<std::unique_ptr<Analyzer>> analyzers;
    analyzers.push_back(std::make_unique<VehicleAnalyzer>());
    analyzers.push_back(std::make_unique<DurationAnalyzer>());
    analyzers.push_back(std::make_unique<AltitudeAnalyzer>());
    analyzers.push_back(std::make_unique<SpeedAnalyzer>());
    analyzers.push_back(std::make_unique<DistanceAnalyzer>());
    analyzers.push_back(std::make_unique<BatteryAnalyzer>());
    analyzers.push_back(std::make_unique<SatelliteAnalyzer>());
    analyzers.push_back(std::make_unique<ModeAnalyzer>());
    analyzers.push_back(std::make_unique<ErrorAnalyzer>());
    return analyzers;
}

}  // namespace flightlog
