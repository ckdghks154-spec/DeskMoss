cmake_minimum_required(VERSION 3.24)
project(DeskMoss VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(STEAM "Enable Steamworks SDK" OFF)
option(DESKMOSS_TESTS "Build unit tests" ON)

include(FetchContent)

# 1. raylib 5.5
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.zip
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# 2. nlohmann/json
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

# 3. doctest
FetchContent_Declare(
    doctest
    URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.11.zip
)
FetchContent_MakeAvailable(doctest)

# Source files
set(DESKMOSS_SOURCES
    src/main.cpp
    src/window_win32.cpp
    src/input_counter.cpp
    src/econ.cpp
    src/garden.cpp
    src/mossling.cpp
    src/shop.cpp
    src/save.cpp
    src/achievements.cpp
    src/steam_adapter.cpp
)

add_executable(DeskMoss WIN32 ${DESKMOSS_SOURCES})

target_link_libraries(DeskMoss PRIVATE raylib nlohmann_json::nlohmann_json)

if(WIN32)
    target_link_libraries(DeskMoss PRIVATE shell32 user32 gdi32 winmm ole32)
endif()

if(STEAM)
    target_compile_definitions(DeskMoss PRIVATE ENABLE_STEAM=1)
    # Add Steamworks include/lib paths if needed
endif()

# Tests
if(DESKMOSS_TESTS)
    enable_testing()
    add_executable(DeskMossTests
        tests/test_econ.cpp
        tests/test_save.cpp
        tests/test_achievements.cpp
        src/econ.cpp
        src/save.cpp
        src/achievements.cpp
    )
    target_link_libraries(DeskMossTests PRIVATE doctest::doctest nlohmann_json::nlohmann_json)
    add_test(NAME AllTests COMMAND DeskMossTests)
endif()
