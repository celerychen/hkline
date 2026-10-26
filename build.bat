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

cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /I src ^
   /Fo:obj\ ^
   src\main.cpp src\AppState.cpp src\ChartView.cpp src\Renderer.cpp src\LocalDataLoader.cpp src\DrawCommand.cpp src\IndicatorCatalog.cpp ^
   src\IndicatorManager.cpp src\KeyboardWizard.cpp src\Painter.cpp src\InputController.cpp src\AppMenu.cpp ^
   src\formula\FormulaCore.cpp src\formula\FnMaMath.cpp src\formula\FnStat.cpp ^
   src\formula\FnRef.cpp src\formula\FnLogic.cpp src\formula\FnIndicator.cpp src\formula\DrawFunctions.cpp ^
   /Fe:kline.exe ^
   /link /SUBSYSTEM:WINDOWS d2d1.lib dwrite.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 (
  echo [FAIL] build failed
  exit /b %RC%
)
echo [OK] kline.exe generated
