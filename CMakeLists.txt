cmake_minimum_required(VERSION 3.20)
project(flightlog VERSION 0.1.0 LANGUAGES CXX)

# Tek başına derlenince varsayılan olarak hızlı ama hata ayıklanabilir sürüm üret
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Derleme türü" FORCE)
endif()

option(FLIGHTLOG_BUILD_TESTS "Birim testlerini derle" ON)
option(FLIGHTLOG_SANITIZE "ASan ve UBSan ile derle" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(FLIGHTLOG_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# Uyarı bayrakları yalnızca kendi hedeflerimize uygulanır, Catch2'ye değil
function(flightlog_enable_warnings target_name)
  target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()

# Çözücü, analiz ve dışa aktarma kodunun tamamı: hem araç hem testler kullanır
add_library(flightlog_core STATIC
  src/analysis/altitude_analyzer.cpp
  src/analysis/battery_analyzer.cpp
  src/analysis/default_analyzers.cpp
  src/analysis/distance_analyzer.cpp
  src/analysis/duration_analyzer.cpp
  src/analysis/error_analyzer.cpp
  src/analysis/field_aliases.cpp
  src/analysis/flight_only_analyzer.cpp
  src/analysis/flight_phase_tracker.cpp
  src/analysis/geo.cpp
  src/analysis/gps_fix_filter.cpp
  src/analysis/mode_analyzer.cpp
  src/analysis/mode_names.cpp
  src/analysis/primary_instance_filter.cpp
  src/analysis/satellite_analyzer.cpp
  src/analysis/speed_analyzer.cpp
  src/analysis/vehicle_analyzer.cpp
  src/analysis/vehicle_detector.cpp
  src/core/byte_cursor.cpp
  src/core/byte_source.cpp
  src/core/message.cpp
  src/core/message_catalog.cpp
  src/core/text_encoding.cpp
  src/dataflash/dataflash_reader.cpp
  src/dataflash/field_decoder.cpp
  src/dataflash/format_table.cpp
  src/export/csv_exporter.cpp
  src/export/json_report_writer.cpp
  src/export/text_report_writer.cpp
  src/export/value_formatter.cpp
)
target_include_directories(flightlog_core PUBLIC include PRIVATE src)
flightlog_enable_warnings(flightlog_core)

# Alt komutlar: testler de aynı kodu süreç başlatmadan çalıştırır
add_library(flightlog_commands STATIC
  src/cli/application.cpp
  src/cli/command_line.cpp
  src/cli/export_command.cpp
  src/cli/info_command.cpp
  src/cli/log_session.cpp
  src/cli/summary_command.cpp
)
target_include_directories(flightlog_commands PUBLIC src)
target_link_libraries(flightlog_commands PUBLIC flightlog_core)
target_compile_definitions(flightlog_commands PRIVATE FLIGHTLOG_VERSION="${PROJECT_VERSION}")
flightlog_enable_warnings(flightlog_commands)

# Komut satırı aracı
add_executable(flightlog_cli src/cli/main.cpp)
set_target_properties(flightlog_cli PROPERTIES OUTPUT_NAME flightlog)
target_link_libraries(flightlog_cli PRIVATE flightlog_commands)
flightlog_enable_warnings(flightlog_cli)

include(GNUInstallDirs)
install(TARGETS flightlog_cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(FLIGHTLOG_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
