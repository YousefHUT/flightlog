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
  src/core/byte_cursor.cpp
  src/core/byte_source.cpp
  src/core/message.cpp
  src/core/text_encoding.cpp
  src/dataflash/dataflash_reader.cpp
  src/dataflash/field_decoder.cpp
  src/dataflash/format_table.cpp
)
target_include_directories(flightlog_core PUBLIC include PRIVATE src)
flightlog_enable_warnings(flightlog_core)

if(FLIGHTLOG_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
