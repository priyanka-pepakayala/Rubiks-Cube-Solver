cmake_minimum_required(VERSION 3.14)

project(rubiks_cube_solver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O2")

add_library(rcs_core STATIC
    src/Cube.cpp
    src/Move.cpp
    src/IDDFSolver.cpp
    src/IDAStarSolver.cpp
)

target_include_directories(rcs_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(rubiks_solver
    src/main.cpp
)

target_link_libraries(rubiks_solver
    PRIVATE rcs_core
)

add_executable(rcs_tests
    tests/test_solver.cpp
)

target_link_libraries(rcs_tests
    PRIVATE rcs_core
)

add_executable(rcs_benchmark
    benchmarks/benchmark.cpp
)

target_link_libraries(rcs_benchmark
    PRIVATE rcs_core
)

enable_testing()

add_test(
    NAME rcs_tests
    COMMAND rcs_tests
)