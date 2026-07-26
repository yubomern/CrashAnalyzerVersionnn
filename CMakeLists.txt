cmake_minimum_required(VERSION 3.16)
project(crash_analyzer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SQLITE3 IMPORTED_TARGET sqlite3)
endif()

if(SQLITE3_FOUND)
    set(SQLITE3_LINK_TARGET PkgConfig::SQLITE3)
else()
    find_package(SQLite3 QUIET)
    if(SQLite3_FOUND AND TARGET SQLite::SQLite3)
        set(SQLITE3_LINK_TARGET SQLite::SQLite3)
    else()
        set(SQLITE3_LINK_TARGET "")
        message(WARNING "SQLite3 not found. crash_report.db export will be disabled.")
    endif()
endif()

find_package(nlohmann_json 3.9 QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

add_executable(crash_analyzer
    src/main.cpp
    src/CoreFileParser.cpp
    src/PatternMatcher.cpp
    src/SolutionProposer.cpp
    src/CSVExporter.cpp
    src/JSONExporter.cpp
    src/DBExporter.cpp
)

target_include_directories(crash_analyzer PRIVATE include)
target_link_libraries(crash_analyzer PRIVATE nlohmann_json::nlohmann_json)
if(SQLITE3_LINK_TARGET)
    target_link_libraries(crash_analyzer PRIVATE ${SQLITE3_LINK_TARGET})
    target_compile_definitions(crash_analyzer PRIVATE CRASH_ANALYZER_HAS_SQLITE=1)
else()
    target_compile_definitions(crash_analyzer PRIVATE CRASH_ANALYZER_HAS_SQLITE=0)
endif()

# Raspberry Pi (aarch64) cross-build:
#   cmake -B build-arm -DCMAKE_TOOLCHAIN_FILE=arm64_toolchain.cmake
#   cmake --build build-arm

