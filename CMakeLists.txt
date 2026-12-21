cmake_minimum_required(VERSION 3.24)
project(DeskMoss LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
  src/mossling.cpp
)
target_link_libraries(DeskMoss PRIVATE raylib comctl32 shell32 dwmapi)
if(MSVC)
  # 콘솔 창 없이 main() 으로 시작
  target_link_options(DeskMoss PRIVATE /ENTRY:mainCRTStartup)
  target_compile_options(DeskMoss PRIVATE /W4 /utf-8)
endif()
