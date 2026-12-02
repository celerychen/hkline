@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\dsltrend rmdir /s /q build\obj\dsltrend
if exist build\bin\dsl_trend_perf.exe del /q build\bin\dsl_trend_perf.exe
mkdir build\obj\dsltrend 2>nul
if not exist build\bin mkdir build\bin 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src /I src\indicators\fiv_ts ^
   /Fo:build\obj\dsltrend\ ^
   src\indicators\fiv_ts\dsl\DslTrend.cpp ^
   src\indicators\fiv_ts\dsl\DslOps.cpp ^
   src\indicators\fiv_ts\dsl\DslCond.cpp ^
   src\indicators\fiv_ts\dsl\DslMath.cpp ^
   src\indicators\fiv_ts\dsl\DslTable.cpp ^
   src\indicators\fiv_ts\fiv_ts_max.cpp ^
   src\indicators\fiv_ts\fiv_ts_min.cpp ^
   tests\dsl_trend_perf.cpp ^
   /Fe:build\bin\dsl_trend_perf.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] dsl_trend_perf.exe generated
