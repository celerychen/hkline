@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
pushd "%~dp0..\.."
mkdir build\obj\macd 2>nul
mkdir build\bin 2>nul
set "INCS=/I src /I src\core /I src\data /I src\features /I src\backtest /I src\indicators\fiv_ts"
cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /D_CRT_SECURE_NO_WARNINGS %INCS% ^
   /Fo:build\obj\macd\ ^
   build\tests\test_macd_strategy.cpp ^
   src\backtest\backtest.cpp src\backtest\metrics.cpp ^
   src\features\Indicator.cpp ^
   src\data\TdxDayLoader.cpp src\data\AdjustFactorStore.cpp ^
   src\platform\win\FsWin32.cpp ^
   /Fe:build\bin\test_macd_strategy.exe /link /SUBSYSTEM:CONSOLE ole32.lib shell32.lib uuid.lib
if errorlevel 1 ( echo BUILD_FAIL & popd & exit /b 1 )
popd
echo === run test_macd_strategy (sh600000) ===
build\bin\test_macd_strategy.exe sh600000 C:\new_tdx64\vipdoc database\adjust_factors.json
echo EXIT=%errorlevel%
