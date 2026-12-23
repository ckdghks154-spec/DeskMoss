@echo off
rem Desk Moss build. Needs Visual Studio 2022 (Build Tools OK). raylib is fetched on first build.
rem (ASCII only: cmd.exe misreads UTF-8 Korean in .bat files. See README.)
setlocal
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set VSDIR=%%i
if not defined VSDIR (echo Visual Studio 2022 not found. & exit /b 1)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
rem Team sync: fetch latest main and merge it into this branch (tools/sync.cmake). Skip with: set DM_NO_SYNC=1
if not defined DM_NO_SYNC cmake -P "%~dp0tools\sync.cmake"
rem "build.bat dev" = developer build (max dew, separate save.dev.json). Never ship it.
if /i "%~1"=="dev" (
  cmake -S "%~dp0." -B "%~dp0build-dev" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDESKMOSS_DEV=ON || exit /b 1
  cmake --build "%~dp0build-dev" --target DeskMoss || exit /b 1
  echo.
  echo Done: %~dp0build-dev\DeskMoss-dev.exe
  exit /b 0
)
cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build "%~dp0build" || exit /b 1
echo.
echo Done: %~dp0build\DeskMoss.exe
