@echo off
chcp 65001 >nul

REM ========== Configuration ==========
set QT_DIR=E:\tool\installer_pkg\Qt5.15.2\5.15.2\msvc2019
set FFMPEG_DIR=E:\code\QT_PRJ\PRO\demo\Demo_RtspPlayer\3rdparty\ffmpeg-n5.1-latest-win32-gpl-shared-5.1
set VS_DIR=E:\tool\Visual Studio\Community

REM Detect Qt arch
"%QT_DIR%\bin\qmake.exe" -query QMAKE_SPEC > temp_spec.txt 2>nul
set /p QMAKE_SPEC=<temp_spec.txt
del temp_spec.txt 2>nul

set QT_ARCH=win32
set VCVARS_ARCH=x86
set GENERATOR_ARG=-A Win32
set CMAKE_GEN=Visual Studio 18 2026
echo %QMAKE_SPEC% | findstr "win64" >nul && (
    set QT_ARCH=win64
    set VCVARS_ARCH=x64
    set GENERATOR_ARG=-A x64
)

echo.
echo =========================================
echo MiniFFmpegPlayer Build
echo =========================================
echo Qt:       %QT_DIR%
echo FFmpeg:   %FFMPEG_DIR%
echo VS:       %VS_DIR%
echo Gen:      %CMAKE_GEN% %GENERATOR_ARG%
echo =========================================
echo.

if not exist build mkdir build

REM Entire build in cmd /c so vcvarsall env propagates to cmake
cmd /c (
    call "%VS_DIR%\VC\Auxiliary\Build\vcvarsall.bat" %VCVARS_ARCH%
    if errorlevel 1 (
        echo [ERROR:vcvarsall.bat] Failed
        exit /b 1
    )
    echo [1/2] Configuring CMake...
    cmake -G "%CMAKE_GEN%" %GENERATOR_ARG% -DCMAKE_PREFIX_PATH="%QT_DIR%" -DFFMPEG_DIR="%FFMPEG_DIR%" -DQT_DIR="%QT_DIR%" -DCMAKE_BUILD_TYPE=Release -S . -B build
    if errorlevel 1 (
        echo.
        echo CMake config FAILED!
        exit /b 1
    )
    echo.
    echo [2/2] Building...
    cmake --build build --config Release
    if errorlevel 1 (
        echo Build FAILED!
        exit /b 1
    )
    echo.
    echo SUCCESS!
    echo Output: build\Release\MiniFFmpegPlayer.exe
)

echo.
pause