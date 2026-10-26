@echo off
setlocal
if not exist "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
  echo [ERROR] vcvars64.bat not found
  exit /b 1
)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0"

rem clean before rebuild
if exist obj_formula rmdir /s /q obj_formula
if exist formula_test.exe del /q formula_test.exe
mkdir obj_formula 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src ^
   /Fo:obj_formula\ ^
   src\formula\FormulaCore.cpp src\formula\FnMaMath.cpp src\formula\FnStat.cpp ^
   src\formula\FnRef.cpp src\formula\FnLogic.cpp src\formula\FnIndicator.cpp ^
   src\formula\DrawFunctions.cpp src\DrawCommand.cpp src\ChartView.cpp src\Renderer.cpp ^
   src\IndicatorCatalog.cpp ^
   src\Indicator.cpp src\formula\FormulaSelfTest.cpp ^
   /Fe:formula_test.exe ^
   /link d2d1.lib dwrite.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] formula_test.exe generated
