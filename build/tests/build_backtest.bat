@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
pushd "%~dp0..\.."
mkdir build\obj\backtest 2>nul
mkdir build\bin 2>nul
set "INCS=/I src /I src\core /I src\backtest /I src\indicators\fiv_ts"
cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /D_CRT_SECURE_NO_WARNINGS %INCS% ^
   /Fo:build\obj\backtest\ ^
   src\backtest\backtest.cpp src\backtest\metrics.cpp build\tests\test_backtest.cpp ^
   /Fe:build\bin\test_backtest.exe /link /SUBSYSTEM:CONSOLE
if errorlevel 1 ( echo BUILD_FAIL & popd & exit /b 1 )
popd
echo === run test_backtest ===
build\bin\test_backtest.exe
echo EXIT=%errorlevel%
