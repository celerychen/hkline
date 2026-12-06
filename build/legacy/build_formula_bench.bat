@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\formula rmdir /s /q build\obj\formula
if exist build\bin\formula_bench.exe del /q build\bin\formula_bench.exe
mkdir build\obj\formula 2>nul
if not exist build\bin mkdir build\bin 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src ^
   /Fo:build\obj\formula\ ^
   src\formula\FormulaCore.cpp src\formula\FnMaMath.cpp src\formula\FnStat.cpp ^
   src\formula\FnRef.cpp src\formula\FnLogic.cpp src\formula\FnIndicator.cpp ^
   src\Indicator.cpp src\LocalDataLoader.cpp src\formula\FormulaBench.cpp ^
   /Fe:build\bin\formula_bench.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] formula_bench.exe generated
