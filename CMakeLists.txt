cmake_minimum_required(VERSION 3.24)
file(STRINGS "${CMAKE_SOURCE_DIR}/VERSION" DM_VERSION_RAW LIMIT_COUNT 1)
string(STRIP "${DM_VERSION_RAW}" DM_VERSION)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" DM_CMAKE_VERSION "${DM_VERSION}")
if(NOT DM_CMAKE_VERSION)
  set(DM_CMAKE_VERSION "0.0.0")
endif()
project(DeskMoss VERSION ${DM_CMAKE_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# C++ 런타임을 exe 안에 넣는다 — VC++ 재배포 패키지가 없는 PC 에서도 켜지게 (raylib·GLFW 까지 같은 설정)
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "" FORCE)

set(DM_GIT_SHA "unknown")
set(DM_GIT_BRANCH "unknown")
if(EXISTS "${CMAKE_SOURCE_DIR}/.git")
  find_package(Git QUIET)
  if(GIT_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
                    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                    OUTPUT_VARIABLE _sha OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_sha)
      set(DM_GIT_SHA "${_sha}")
    endif()
    execute_process(COMMAND "${GIT_EXECUTABLE}" symbolic-ref --short -q HEAD
                    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                    OUTPUT_VARIABLE _br OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_br)
      set(DM_GIT_BRANCH "${_br}")
    endif()
    # 팀 규칙 훅(.githooks: 비밀키 차단·커밋 형식·테스트 게이트·main 보호)을 빌드할 때 자동으로 켠다. CI 에서는 건너뜀
    if(NOT DEFINED ENV{CI})
      execute_process(COMMAND "${GIT_EXECUTABLE}" config core.hooksPath .githooks
                      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_QUIET ERROR_QUIET)
    endif()
  endif()
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# raylib 5.5 — 필요한 모듈만, 1ms 타이머(노트북 전력 소모, 선행조사 함정 #2)는 끈다
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_WINMM_HIGHRES_TIMER OFF CACHE BOOL "" FORCE)
# 프레임 사이 대기의 마지막 5% 를 CPU 를 쓰며 기다리는 기능도 끈다 (NOTES.md 2026-12-22 · 대기 중 CPU)
set(SUPPORT_PARTIALBUSY_WAIT_LOOP OFF CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RMODELS OFF CACHE BOOL "" FORCE)
set(SUPPORT_SCREEN_CAPTURE OFF CACHE BOOL "" FORCE)
set(SUPPORT_GIF_RECORDING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(raylib)

# exe 아이콘과 파일 속성의 버전 정보 (그림은 tools/make_icon.py)
configure_file(res/DeskMoss.rc.in "${CMAKE_BINARY_DIR}/DeskMoss.rc" @ONLY)
add_executable(DeskMoss WIN32
  src/main.cpp
  src/window_win32.cpp
  src/menu_win32.cpp
  src/desktop_win32.cpp
  src/strip_window.cpp
  src/art.cpp
  src/art_decor.cpp
  src/art_env.cpp
  src/art_moss.cpp
  src/mossling.cpp
  src/world.cpp
  src/prop_layout.cpp
  src/econ.cpp
  src/garden.cpp
  src/save.cpp
  src/achievements.cpp
  src/petting.cpp
  src/decor_fx.cpp
  src/art_kit.cpp
  src/art_ui.cpp
  src/art_species.cpp
  src/gacha.cpp
  src/steam_adapter.cpp
  src/shop.cpp
  src/shop_input.cpp
  src/input_counter.cpp
  src/scene.cpp
  src/sound.cpp
  "${CMAKE_BINARY_DIR}/DeskMoss.rc"
)
target_link_libraries(DeskMoss PRIVATE raylib comctl32 shell32 dwmapi advapi32 wtsapi32)
target_compile_definitions(DeskMoss PRIVATE
  DM_VERSION="${DM_VERSION}"
  DM_GIT_SHA="${DM_GIT_SHA}"
  DM_GIT_BRANCH="${DM_GIT_BRANCH}"
)
if(MSVC)
  # 콘솔 창 없이 main() 으로 시작
  target_link_options(DeskMoss PRIVATE /ENTRY:mainCRTStartup)
  target_compile_options(DeskMoss PRIVATE /W4 /utf-8)
endif()

# 개발자 빌드 (이슬 가득 + save.dev.json 에 따로 저장, 화면 왼쪽 위 DEV): 기본은 끔 — CI·릴리스 exe 에는 들어가지 않는다.
# 켜려면 build.bat dev (build-dev\DeskMoss-dev.exe) 또는 -DDESKMOSS_DEV=ON
option(DESKMOSS_DEV "개발자 전용 빌드 (배포 금지)" OFF)
if(DESKMOSS_DEV)
  target_compile_definitions(DeskMoss PRIVATE DM_DEV=1)
  set_target_properties(DeskMoss PROPERTIES OUTPUT_NAME DeskMoss-dev)
endif()

# Steam (기획안 8장): 기본은 끔. 켜려면 -DSTEAM=ON -DSTEAMWORKS_SDK=<Steamworks SDK 의 sdk 폴더>
option(STEAM "Steamworks 연동 (SDK 필요)" OFF)
set(STEAMWORKS_SDK "" CACHE PATH "Steamworks SDK 의 sdk 폴더 (public/steam/steam_api.h 가 있는 곳)")
if(STEAM)
  if(NOT EXISTS "${STEAMWORKS_SDK}/public/steam/steam_api.h")
    message(FATAL_ERROR "STEAM=ON 이면 STEAMWORKS_SDK 에 sdk 폴더 경로가 필요합니다 (public/steam/steam_api.h)")
  endif()
  target_include_directories(DeskMoss PRIVATE "${STEAMWORKS_SDK}/public")
  target_link_libraries(DeskMoss PRIVATE "${STEAMWORKS_SDK}/redistributable_bin/win64/steam_api64.lib")
  target_compile_definitions(DeskMoss PRIVATE DM_STEAM=1)
  add_custom_command(TARGET DeskMoss POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${STEAMWORKS_SDK}/redistributable_bin/win64/steam_api64.dll" "$<TARGET_FILE_DIR:DeskMoss>")
endif()

# 테스트 (기획안 10장, R4: 외부 라이브러리 없음)
enable_testing()
add_executable(test_decor_anim tests/test_decor_anim.cpp)
if(MSVC)
  target_compile_options(test_decor_anim PRIVATE /W4 /utf-8)
endif()
add_test(NAME decor_anim COMMAND test_decor_anim)
add_executable(test_econ tests/test_econ.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_econ PRIVATE /W4 /utf-8)
endif()
add_test(NAME econ COMMAND test_econ)
add_executable(test_moss_art tests/test_moss_art.cpp src/art_moss.cpp)
target_link_libraries(test_moss_art PRIVATE raylib)
if(MSVC)
  target_compile_options(test_moss_art PRIVATE /W4 /utf-8)
endif()
add_test(NAME moss_art COMMAND test_moss_art)
add_executable(test_garden tests/test_garden.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_garden PRIVATE /W4 /utf-8)
endif()
add_test(NAME garden COMMAND test_garden)
add_executable(test_save tests/test_save.cpp src/save.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_save PRIVATE /W4 /utf-8)
endif()
add_test(NAME save COMMAND test_save)
add_executable(test_achievements tests/test_achievements.cpp src/achievements.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_achievements PRIVATE /W4 /utf-8)
endif()
add_test(NAME achievements COMMAND test_achievements)
add_executable(test_petting tests/test_petting.cpp src/petting.cpp)
if(MSVC)
  target_compile_options(test_petting PRIVATE /W4 /utf-8)
endif()
add_test(NAME petting COMMAND test_petting)
add_executable(test_mossling tests/test_mossling.cpp src/mossling.cpp)
if(MSVC)
  target_compile_options(test_mossling PRIVATE /W4 /utf-8)
endif()
add_test(NAME mossling COMMAND test_mossling)
add_executable(test_growth tests/test_growth.cpp)
if(MSVC)
  target_compile_options(test_growth PRIVATE /W4 /utf-8)
endif()
add_test(NAME growth COMMAND test_growth)
add_executable(test_props tests/test_props.cpp src/prop_layout.cpp)
target_link_libraries(test_props PRIVATE raylib)
if(MSVC)
  target_compile_options(test_props PRIVATE /W4 /utf-8)
endif()
add_test(NAME props COMMAND test_props)
add_executable(test_strip_drag tests/test_strip_drag.cpp)
if(MSVC)
  target_compile_options(test_strip_drag PRIVATE /W4 /utf-8)
endif()
add_test(NAME strip_drag COMMAND test_strip_drag)
add_executable(test_decor tests/test_decor.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_decor PRIVATE /W4 /utf-8)
endif()
add_test(NAME decor COMMAND test_decor)
add_executable(test_kit tests/test_kit.cpp)
if(MSVC)
  target_compile_options(test_kit PRIVATE /W4 /utf-8)
endif()
add_test(NAME kit COMMAND test_kit)
add_executable(test_gacha tests/test_gacha.cpp src/gacha.cpp)
if(MSVC)
  target_compile_options(test_gacha PRIVATE /W4 /utf-8)
endif()
add_test(NAME gacha COMMAND test_gacha)

add_executable(test_stardust tests/test_stardust.cpp src/gacha.cpp src/garden.cpp src/econ.cpp)
if(MSVC)
  target_compile_options(test_stardust PRIVATE /W4 /utf-8)
endif()
add_test(NAME stardust COMMAND test_stardust)
add_executable(test_shop tests/test_shop.cpp src/shop_input.cpp src/garden.cpp src/econ.cpp src/gacha.cpp)
if(MSVC)
  target_compile_options(test_shop PRIVATE /W4 /utf-8)
endif()
add_test(NAME shop COMMAND test_shop)
