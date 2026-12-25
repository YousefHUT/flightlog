#include "analysis/default_analyzers.hpp"

#include "analysis/altitude_analyzer.hpp"
#include "analysis/battery_analyzer.hpp"
#include "analysis/distance_analyzer.hpp"
#include "analysis/duration_analyzer.hpp"
#include "analysis/error_analyzer.hpp"
#include "analysis/flight_only_analyzer.hpp"
#include "analysis/mode_analyzer.hpp"
#include "analysis/satellite_analyzer.hpp"
#include "analysis/speed_analyzer.hpp"
#include "analysis/vehicle_analyzer.hpp"

namespace flightlog {

namespace {

// AnalyzerType analizini yalnızca uçuş sırasındaki mesajları görecek biçimde kurar.
template <typename AnalyzerType>
std::unique_ptr<Analyzer> makeFlightOnly() {
    return std::make_unique<FlightOnlyAnalyzer>([] { return std::make_unique<AnalyzerType>(); });
}

}  // namespace

std::vector<std::unique_ptr<Analyzer>> makeDefaultAnalyzers() {
    // Kurulan analizler; sıra, rapordaki sıradır
    std::vector<std::unique_ptr<Analyzer>> analyzers;
    analyzers.push_back(std::make_unique<VehicleAnalyzer>());
    analyzers.push_back(std::make_unique<DurationAnalyzer>());
    analyzers.push_back(makeFlightOnly<AltitudeAnalyzer>());
    analyzers.push_back(makeFlightOnly<SpeedAnalyzer>());
    analyzers.push_back(makeFlightOnly<DistanceAnalyzer>());
    analyzers.push_back(makeFlightOnly<BatteryAnalyzer>());
    analyzers.push_back(makeFlightOnly<SatelliteAnalyzer>());
    analyzers.push_back(std::make_unique<ModeAnalyzer>());
    analyzers.push_back(std::make_unique<ErrorAnalyzer>());
    return analyzers;
}

}  // namespace flightlog
