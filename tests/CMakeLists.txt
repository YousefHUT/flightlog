include(FetchContent)

# Test çatısı: tek dış bağımlılık, sürümü sabit
FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.16.1
  GIT_SHALLOW TRUE
  SYSTEM
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(flightlog_tests
  test_byte_cursor.cpp
  test_csv_exporter.cpp
  test_dataflash_reader.cpp
  test_event_analyzers.cpp
  test_export_command.cpp
  test_field_decoder.cpp
  test_flight_phase.cpp
  test_format_table.cpp
  test_golden.cpp
  test_info_command.cpp
  test_message.cpp
  test_numeric_analyzers.cpp
  test_report_writers.cpp
  test_summary_command.cpp
  test_text_encoding.cpp
)
# Testler iç başlıklara da erişir
target_include_directories(flightlog_tests PRIVATE ${PROJECT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(flightlog_tests PRIVATE flightlog_commands Catch2::Catch2WithMain)
target_compile_definitions(flightlog_tests PRIVATE FLIGHTLOG_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
flightlog_enable_warnings(flightlog_tests)
catch_discover_tests(flightlog_tests)

# Grafik betiğinin testi: python3 varsa çalışır, matplotlib yoksa atlanır.
# FindPython3 PATH'tekinden farklı bir sürüm seçebildiği için doğrudan python3 aranır.
find_program(FLIGHTLOG_PYTHON python3)
if(FLIGHTLOG_PYTHON)
  add_test(NAME plot_script
    COMMAND ${FLIGHTLOG_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/test_plot.py $<TARGET_FILE:flightlog_cli>)
  set_tests_properties(plot_script PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
endif()
