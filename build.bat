@echo off
setlocal
if not exist "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
  echo [ERROR] vcvars64.bat not found
  exit /b 1
)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
  echo [ERROR] vcvars64 init failed
  exit /b 1
)

pushd "%~dp0"

rem clean before rebuild
if exist obj rmdir /s /q obj
if exist kline.exe del /q kline.exe
mkdir obj 2>nul

cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX ^
   /Fo:obj\ ^
   src\main.cpp src\ChartView.cpp src\Indicator.cpp src\Renderer.cpp src\LocalDataLoader.cpp ^
   /Fe:kline.exe ^
   /link /SUBSYSTEM:WINDOWS d2d1.lib dwrite.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 (
  echo [FAIL] build failed
  exit /b %RC%
)
echo [OK] kline.exe generated
