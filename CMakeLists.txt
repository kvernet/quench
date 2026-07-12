cmake_minimum_required(VERSION 3.28)
project(quench VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# === Compiler Warnings ===
if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wold-style-cast)
endif()

# === Options ===
option(BUILD_TESTS "Build tests" ON)
option(ENABLE_PAPI "Enable PAPI hardware counters" OFF)

# === Dependencies ===
find_package(Catch2 3.15 REQUIRED)

# === Library ===
add_library(quenchcore
    src/graph.cpp
    src/exact_solver.cpp
    src/greedy_solver.cpp
    src/annealing_solver.cpp
    src/benchmark.cpp
)

target_include_directories(quenchcore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# === Executable ===
add_executable(quench
    app/main.cpp
)

target_link_libraries(quench
    PRIVATE
        quenchcore
)


# === PAPI ===
if(ENABLE_PAPI)
    if(DEFINED PAPI_DIR)
        find_library(PAPI_LIBRARY papi
            PATHS ${PAPI_DIR}/lib
            NO_DEFAULT_PATH
        )
        find_path(PAPI_INCLUDE_DIR papi.h
            PATHS ${PAPI_DIR}/include
            NO_DEFAULT_PATH
        )
    else()
        find_library(PAPI_LIBRARY papi)
        find_path(PAPI_INCLUDE_DIR papi.h)
    endif()

    if(PAPI_LIBRARY AND PAPI_INCLUDE_DIR)
        target_link_libraries(quenchcore PUBLIC ${PAPI_LIBRARY})
        target_include_directories(quenchcore PUBLIC ${PAPI_INCLUDE_DIR})
        target_compile_definitions(quenchcore PUBLIC QERT_HAS_PAPI)
        message(STATUS "PAPI enabled: ${PAPI_LIBRARY}")
    else()
        message(FATAL_ERROR "PAPI requested but not found. Install libpapi-dev or set -DPAPI_DIR=/path/to/papi")
    endif()
endif()

# === Tests ===
if(BUILD_TESTS)
    enable_testing()

    add_executable(quench_tests
        tests/test_graph.cpp
        tests/test_exact_solver.cpp
        tests/test_greedy_solver.cpp
        tests/test_annealing_solver.cpp
        tests/test_benchmark.cpp
    )

    target_link_libraries(quench_tests
        PRIVATE
            quenchcore
            Catch2::Catch2WithMain
    )

    include(CTest)
    include(Catch)

    catch_discover_tests(quench_tests)
endif()
