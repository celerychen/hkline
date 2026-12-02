@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\dsleval rmdir /s /q build\obj\dsleval
if exist build\bin\dsl_eval_test.exe del /q build\bin\dsl_eval_test.exe
mkdir build\obj\dsleval 2>nul
if not exist build\bin mkdir build\bin 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src /I src\indicators\fiv_ts ^
   /Fo:build\obj\dsleval\ ^
   src\dsl\Lexer.cpp src\dsl\Parser.cpp src\dsl\Binder.cpp src\dsl\Evaluator.cpp src\dsl\UserFormula.cpp ^
   src\indicators\fiv_ts\dsl\DslOps.cpp ^
   src\indicators\fiv_ts\dsl\DslCond.cpp ^
   src\indicators\fiv_ts\dsl\DslMath.cpp ^
   src\indicators\fiv_ts\dsl\DslTable.cpp ^
   src\indicators\fiv_ts\dsl\DslTrend.cpp ^
   src\indicators\fiv_ts\fiv_ts_max.cpp ^
   src\indicators\fiv_ts\fiv_ts_min.cpp ^
   tests\dsl_eval_test.cpp ^
   /Fe:build\bin\dsl_eval_test.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] dsl_eval_test.exe generated
