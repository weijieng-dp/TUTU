@echo off
setlocal enableextensions enabledelayedexpansion

rem === Clean and (re)create build dir ===

mkdir build

cd lib

if not exist vcpkg (
git clone https://github.com/microsoft/vcpkg.git 
)

cd..

set "curDir=%~dp0"
pushd "%curDir%build" ||	 (
  echo Failed to enter build directory.
  exit /b 1
)	

rem ---- Pick Visual Studio version (2026 or 2022) ----
rem Usage: run.bat          -> newest installed Visual Studio
rem        run.bat 2022     -> force Visual Studio 2022
rem        run.bat 2026     -> force Visual Studio 2026
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VS_RANGE="
if /i "%~1"=="2022" set "VS_RANGE=-version [17.0,18.0)"
if /i "%~1"=="2026" set "VS_RANGE=-version [18.0,19.0)"

set "VS_PATH="
set "VS_VER="
if exist "!VSWHERE!" (
  for /f "usebackq delims=" %%i in (`"!VSWHERE!" -latest -prerelease -products * !VS_RANGE! -property installationPath`) do set "VS_PATH=%%i"
  for /f "usebackq delims=" %%i in (`"!VSWHERE!" -latest -prerelease -products * !VS_RANGE! -property installationVersion`) do set "VS_VER=%%i"
)
if not defined VS_PATH (
  echo No matching Visual Studio installation found. Install Visual Studio 2026 or 2022 with the C++ workload.
  popd
  pause
  exit /b 1
)

set "VS_MAJOR=!VS_VER:~0,2!"
if "!VS_MAJOR!"=="18" (
  set "GENERATOR=Visual Studio 18 2026"
) else if "!VS_MAJOR!"=="17" (
  set "GENERATOR=Visual Studio 17 2022"
) else (
  echo Unsupported Visual Studio version !VS_VER! at "!VS_PATH!".
  popd
  pause
  exit /b 1
)

rem Prefer the CMake bundled with Visual Studio: it always knows its own generator
rem (VS 2026 needs CMake 4.2+, which an older standalone CMake on PATH may not be).
set "CMAKE=cmake"
if exist "!VS_PATH!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
  set "CMAKE=!VS_PATH!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
)
echo Using !GENERATOR! ^(!VS_VER!^)
echo Using CMake: !CMAKE!

rem A build folder configured for another Visual Studio version can't be reused: drop its cache.
if exist CMakeCache.txt (
  findstr /x /c:"CMAKE_GENERATOR:INTERNAL=!GENERATOR!" CMakeCache.txt >nul
  if errorlevel 1 (
    echo Build folder was configured for a different generator, clearing CMake cache.
    del /q CMakeCache.txt
    if exist CMakeFiles rmdir /s /q CMakeFiles
  )
)
rem FetchContent dependencies (_deps\*-subbuild) keep their own caches tied to a generator too
if exist _deps (
  for /d %%d in (_deps\*-subbuild) do (
    if exist "%%d\CMakeCache.txt" (
      findstr /x /c:"CMAKE_GENERATOR:INTERNAL=!GENERATOR!" "%%d\CMakeCache.txt" >nul
      if errorlevel 1 (
        echo Clearing stale dependency sub-build %%d
        rmdir /s /q "%%d"
      )
    )
  )
)

rem ---- Configure (x64) ----
"!CMAKE!" -G "!GENERATOR!" -A x64 ..
if errorlevel 1 (
  echo CMake configure failed.
  popd
  pause
  exit /b 1
)
popd

"!CMAKE!" --build build --target Scripts --config Release
"!CMAKE!" --build build --target Scripts --config Debug
"!CMAKE!" --build build --target Scripts --config Package


echo Builds completed successfully.

pause
