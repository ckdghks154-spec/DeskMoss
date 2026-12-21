cmake_minimum_required(VERSION 3.24)
project(DeskMoss LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 팀 규칙 훅(.githooks: main 직접 커밋 → 자동 브랜치, main 직접 푸시 금지)을 빌드할 때 자동으로 켠다. CI 에서는 건너뜀
if(EXISTS "${CMAKE_SOURCE_DIR}/.git" AND NOT DEFINED ENV{CI})
  find_package(Git QUIET)
  if(GIT_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" config core.hooksPath .githooks
                    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_QUIET ERROR_QUIET)
  endif()
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# raylib 5.5 — 필요한 모듈만, 1ms 타이머(노트북 전력 소모, 선행조사 함정 #2)는 끈다
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_WINMM_HIGHRES_TIMER OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RMODELS OFF CACHE BOOL "" FORCE)
set(SUPPORT_SCREEN_CAPTURE OFF CACHE BOOL "" FORCE)
set(SUPPORT_GIF_RECORDING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(raylib)

add_executable(DeskMoss WIN32
  src/main.cpp
  src/window_win32.cpp
  src/art.cpp
  src/art_env.cpp
  src/mossling.cpp
  src/world.cpp
  src/econ.cpp
  src/garden.cpp
  src/shop.cpp
  src/input_counter.cpp
  src/scene.cpp
  src/sound.cpp
)
target_link_libraries(DeskMoss PRIVATE raylib comctl32 shell32 dwmapi advapi32)
if(MSVC)
  # 콘솔 창 없이 main() 으로 시작
  target_link_options(DeskMoss PRIVATE /ENTRY:mainCRTStartup)
  target_compile_options(DeskMoss PRIVATE /W4 /utf-8)
endif()

# 테스트 (기획안 10장, R4: 외부 라이브러리 없음)
enable_testing()
add_executable(test_econ tests/test_econ.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_econ PRIVATE /W4 /utf-8)
endif()
add_test(NAME econ COMMAND test_econ)
add_executable(test_garden tests/test_garden.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_garden PRIVATE /W4 /utf-8)
endif()
add_test(NAME garden COMMAND test_garden)
