cmake_minimum_required(VERSION 3.14)
project(wagyu LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED on)
set(CMAKE_CXX_EXTENSIONS off)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(WERROR "Add -Werror flag to build (turns warnings into errors)" ON)

# DEBUG enables Wagyu's debug output
add_compile_definitions($<$<CONFIG:Debug>:DEBUG>)

# Enable extra warnings to adhere to https://github.com/mapbox/cpp/issues/37
set(DESIRED_WARNINGS "-Wall -Wextra -Wconversion -Wunreachable-code -Wuninitialized -pedantic-errors -Wold-style-cast -Wno-error=unused-variable -Wshadow -Wfloat-equal -Weffc++")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(DESIRED_WARNINGS "${DESIRED_WARNINGS} -Wmost")
endif()
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${DESIRED_WARNINGS}")

if(WERROR)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror")
endif()

# Header-only dependencies, downloaded at configure time. To build offline,
# point FETCHCONTENT_SOURCE_DIR_GEOMETRY and FETCHCONTENT_SOURCE_DIR_CATCH2 at
# extracted copies of these archives. SOURCE_SUBDIR names a directory that
# doesn't exist, so that their own CMakeLists.txt files aren't used.
include(FetchContent)
if(POLICY CMP0135)
    # Give extracted files the time of extraction
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(geometry
    URL https://github.com/mapbox/geometry.hpp/archive/refs/tags/v2.0.3.tar.gz
    URL_HASH SHA256=9d750d34576069bcc4f39677af08cde2862fbe4b8c0d9af504877c2fae2ae273
    SOURCE_SUBDIR none)
FetchContent_Declare(catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v2.13.10.tar.gz
    URL_HASH SHA256=d54a712b7b1d7708bc7a819a8e6e47b2fde9536f487b89ccbca295072a7d9943
    SOURCE_SUBDIR none)
FetchContent_MakeAvailable(geometry catch2)

include_directories("${PROJECT_SOURCE_DIR}/include")
include_directories(SYSTEM "${geometry_SOURCE_DIR}/include")

enable_testing()

file(GLOB TEST_SOURCES tests/unit/*.cpp)
add_executable(unit-tests ${TEST_SOURCES})
target_include_directories(unit-tests SYSTEM PRIVATE "${catch2_SOURCE_DIR}/single_include/catch2")
add_test(NAME unit-tests COMMAND unit-tests)

# The fixture tests, the fuzzer and the benchmarks need Boost and RapidJSON,
# and the benchmarks also need Boost.Filesystem and Google Benchmark. Each is
# only built when its dependencies are installed.
find_package(Boost CONFIG OPTIONAL_COMPONENTS filesystem)
find_path(RAPIDJSON_INCLUDE_DIR rapidjson/document.h)
find_package(benchmark CONFIG)

if(NOT Boost_FOUND OR NOT RAPIDJSON_INCLUDE_DIR)
    message(STATUS "Not building fixture-tests, fuzzer-tests and bench-tests: Boost or RapidJSON not found")
    return()
endif()

add_executable(fixture-tests tests/fixtures/fixture-tester.cpp)
target_include_directories(fixture-tests SYSTEM PRIVATE "${RAPIDJSON_INCLUDE_DIR}")
target_link_libraries(fixture-tests PRIVATE Boost::headers)
if(EXISTS "${PROJECT_SOURCE_DIR}/tests/geometry-test-data/input-polyjson")
    add_test(NAME fixture-tests
             COMMAND tests/run-geometry-tests.sh $<TARGET_FILE:fixture-tests>
             WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
else()
    message(STATUS "Not running the fixture tests: run 'git submodule update --init' to get tests/geometry-test-data")
endif()

add_executable(fuzzer-tests fuzzer/main.cpp)
target_include_directories(fuzzer-tests SYSTEM PRIVATE "${RAPIDJSON_INCLUDE_DIR}")
target_link_libraries(fuzzer-tests PRIVATE Boost::headers)

if(TARGET Boost::filesystem AND benchmark_FOUND)
    file(GLOB BENCH_SOURCES bench/*.cpp)
    add_executable(bench-tests ${BENCH_SOURCES})
    target_include_directories(bench-tests SYSTEM PRIVATE "${RAPIDJSON_INCLUDE_DIR}")
    target_link_libraries(bench-tests PRIVATE benchmark::benchmark Boost::filesystem)
    # angus.cpp is Angus Johnson's Clipper, which the benchmarks compare
    # against, so don't hold it to Wagyu's warnings
    set_source_files_properties(bench/angus.cpp PROPERTIES COMPILE_OPTIONS "-w")
else()
    message(STATUS "Not building bench-tests: Boost.Filesystem or Google Benchmark not found")
endif()
