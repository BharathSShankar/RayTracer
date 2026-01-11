cmake_minimum_required(VERSION 3.20)
project(HighPerfProject CXX)

# 1. Use modern C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# M1 MAC SPECIFIC: Help CMake find Homebrew libraries
if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
    include_directories("/opt/homebrew/include")
    link_directories("/opt/homebrew/lib")
endif()

# 2. Performance Flags
if(MSVC)
    add_compile_options(/O2 /arch:AVX2)
else()
    # -O3: Max optimization
    # -march=native: Automatically detects M1/M2 and uses ARM NEON instructions
    add_compile_options(-O3 -march=native -Wall -Wextra -g)
    
    # Apple Clang does not need -pthread, but Linux does
    if(NOT APPLE)
        add_compile_options(-pthread)
    endif()
endif()

# 3. Find Packages (example for Project 1 & 3)
# SDL2 is required for window creation and rendering
find_package(SDL2 REQUIRED)
# find_package(benchmark REQUIRED)

# 4. Add your executable
add_executable(MyExecutable src/main.cpp)

# GLM is a header-only library, so we just need to include it
# On macOS with Homebrew, it's already in /opt/homebrew/include
# No linking required for header-only libraries

# 5. Link Libraries
target_link_libraries(MyExecutable PRIVATE SDL2::SDL2)
# target_link_libraries(MyExecutable PRIVATE benchmark::benchmark)

# 6. Testing with Google Test
enable_testing()

# Find GTest (installed via Homebrew on macOS)
find_package(GTest CONFIG REQUIRED)

# Add test executable (no SDL2 dependency needed for unit tests)
add_executable(RunTests tests/test_raytracer.cpp)

# Link GTest libraries
target_link_libraries(RunTests PRIVATE GTest::gtest GTest::gtest_main)

# Register tests with CTest
include(GoogleTest)
gtest_discover_tests(RunTests)
