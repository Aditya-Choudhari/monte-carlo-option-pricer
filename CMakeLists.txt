cmake_minimum_required(VERSION 3.15)

project(live_option_pricer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mc_pricer
    src/main.cpp
    src/black_scholes.cpp
    src/monte_carlo.cpp
    src/csv_writer.cpp
    src/params_loader.cpp
)

target_include_directories(mc_pricer PRIVATE include)

if(MSVC)
    target_compile_options(mc_pricer PRIVATE /W4)
else()
    target_compile_options(mc_pricer PRIVATE -Wall -Wextra -Wpedantic)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        target_compile_options(mc_pricer PRIVATE -O3)
    endif()
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(mc_pricer PRIVATE m)
endif()
