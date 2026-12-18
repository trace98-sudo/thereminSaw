@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

echo ============================================================
echo  ThereminSaw VST3 빌드 (Windows)
echo  필요: Visual Studio 2022 (C++ 데스크톱 개발 워크로드), CMake
echo  처음 실행 시 JUCE를 내려받으므로 인터넷 연결이 필요합니다.
echo ============================================================
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo [오류] CMake를 찾을 수 없습니다.
    echo https://cmake.org/download/ 에서 설치한 뒤 다시 실행하세요.
    pause
    exit /b 1
)

echo [1/2] CMake 구성 중...
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
    echo [오류] CMake 구성에 실패했습니다. Visual Studio 2022가 설치돼 있는지 확인하세요.
    pause
    exit /b 1
)

echo.
echo [2/2] Release 빌드 중... (처음에는 몇 분 걸릴 수 있습니다)
cmake --build build --config Release
if errorlevel 1 (
    echo [오류] 빌드에 실패했습니다.
    pause
    exit /b 1
)

echo.
echo ============================================================
echo  빌드 완료!
echo.
echo  VST3 플러그인:
echo    build\ThereminSaw_artefacts\Release\VST3\ThereminSaw.vst3
echo.
echo  Standalone 실행 파일 (DAW 없이 바로 연주):
echo    build\ThereminSaw_artefacts\Release\Standalone\ThereminSaw.exe
echo.
echo  DAW에서 쓰려면 ThereminSaw.vst3 폴더를 아래 위치에 복사하세요:
echo    C:\Program Files\Common Files\VST3\
echo  복사 후 DAW에서 플러그인 재검색(Rescan)을 실행하세요.
echo ============================================================
echo.
set /p COPY_NOW="지금 VST3 폴더로 복사할까요? (관리자 권한 필요, Y/N): "
if /i "%COPY_NOW%"=="Y" (
    xcopy /E /I /Y "build\ThereminSaw_artefacts\Release\VST3\ThereminSaw.vst3" "C:\Program Files\Common Files\VST3\ThereminSaw.vst3"
    if errorlevel 1 (
        echo 복사에 실패했습니다. 이 파일을 관리자 권한으로 다시 실행하거나 수동으로 복사하세요.
    ) else (
        echo 복사 완료! DAW에서 플러그인을 재검색하세요.
    )
)

pause
endlocal
