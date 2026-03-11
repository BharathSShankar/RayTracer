cmake_minimum_required(VERSION 3.20)
project(HighPerfProject CXX)

# 1. Use modern C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# M1 MAC SPECIFIC: Help CMake find Homebrew libraries
if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
    include_directories("/opt/homebrew/include")
    link_directories("/opt/homebrew/lib")
endif()

# 2. Performance Flags with SIMD optimizations
if(MSVC)
    add_compile_options(/O2 /arch:AVX2)
else()
    # -O3: Max optimization (encourages auto-vectorization)
    # -march=native: Automatically detects M1/M2 and uses ARM NEON instructions
    # -ftree-vectorize: Enable vectorization (usually on with -O3, but explicit is better)
    add_compile_options(-O3 -march=native -Wall -Wextra -g)
    
    # Apple Silicon specific: Ensure ARM64 target for NEON SIMD
    if(APPLE)
        # Detect architecture
        execute_process(
            COMMAND uname -m
            OUTPUT_VARIABLE ARCH_NAME
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        
        if(ARCH_NAME STREQUAL "arm64")
            message(STATUS "Detected Apple Silicon (ARM64) - NEON SIMD enabled")
            # -arch arm64: Ensure native ARM64 compilation (not Rosetta x86_64)
            add_compile_options(-arch arm64)
            
            # Enable additional vectorization optimizations
            # Note: -ffast-math is NOT used as it breaks std::numeric_limits and std::uniform_real_distribution
            # Instead, we use -funroll-loops and rely on -O3 for vectorization
            add_compile_options(-funroll-loops -ftree-vectorize)
            
            # Add compile definition for SIMD verification
            add_compile_definitions(SIMD_NEON_ENABLED=1)
        else()
            message(STATUS "Detected Intel Mac (x86_64) - SSE/AVX SIMD enabled")
            add_compile_definitions(SIMD_SSE_ENABLED=1)
        endif()
    else()
        # Linux/other platforms
        add_compile_options(-pthread)
        link_libraries(pthread)
    endif()
endif()

# 3. Threading support (required for std::thread, std::mutex, etc.)
find_package(Threads REQUIRED)

# 3. Find Packages (example for Project 1 & 3)
# SDL2 is required for window creation and rendering
find_package(SDL2 REQUIRED)

# SDL2_ttf for text rendering - use pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
# find_package(benchmark REQUIRED)

# 4. Add your executable
add_executable(MyExecutable src/main.cpp)

# GLM is a header-only library, so we just need to include it
# On macOS with Homebrew, it's already in /opt/homebrew/include
# No linking required for header-only libraries

# 5. Link Libraries
target_include_directories(MyExecutable PRIVATE ${SDL2_TTF_INCLUDE_DIRS})
target_link_libraries(MyExecutable PRIVATE SDL2::SDL2 ${SDL2_TTF_LIBRARIES} Threads::Threads)
target_link_directories(MyExecutable PRIVATE ${SDL2_TTF_LIBRARY_DIRS})
# target_link_libraries(MyExecutable PRIVATE benchmark::benchmark)

# 6. Headless benchmark (no SDL2 dependency)
add_executable(BenchmarkRayTracer benchmarks/benchmark.cpp)
target_include_directories(BenchmarkRayTracer PRIVATE src)
target_link_libraries(BenchmarkRayTracer PRIVATE Threads::Threads)

# 7. Testing with Google Test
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
