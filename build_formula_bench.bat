@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0"

rem clean before rebuild
if exist obj_bench rmdir /s /q obj_bench
if exist formula_bench.exe del /q formula_bench.exe
mkdir obj_bench 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src ^
   /Fo:obj_bench\ ^
   src\formula\FormulaCore.cpp src\formula\FnMaMath.cpp src\formula\FnStat.cpp ^
   src\formula\FnRef.cpp src\formula\FnLogic.cpp src\formula\FnIndicator.cpp ^
   src\Indicator.cpp src\LocalDataLoader.cpp src\formula\FormulaBench.cpp ^
   /Fe:formula_bench.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] formula_bench.exe generated
