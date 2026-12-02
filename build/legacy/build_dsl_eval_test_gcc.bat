@echo off
setlocal

rem gcc build for DSL evaluator self-test (dual-compile check: cl + gcc both required)
set "GCC_DIR=C:\winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64msvcrt-13.0.0-r1\mingw64\bin"
set "GXX=%GCC_DIR%\g++.exe"

if not exist "%GXX%" ( echo [ERROR] g++ not found & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\dsleval_gcc rmdir /s /q build\obj\dsleval_gcc
if exist build\bin\dsl_eval_test_gcc.exe del /q build\bin\dsl_eval_test_gcc.exe
mkdir build\obj\dsleval_gcc 2>nul
if not exist build\bin mkdir build\bin 2>nul

"%GXX%" -std=c++17 -O2 -static-libstdc++ -static-libgcc -I src -I src\indicators\fiv_ts ^
   src\dsl\Lexer.cpp src\dsl\Parser.cpp src\dsl\Binder.cpp src\dsl\Evaluator.cpp src\dsl\UserFormula.cpp ^
   src\indicators\fiv_ts\dsl\DslOps.cpp ^
   src\indicators\fiv_ts\dsl\DslCond.cpp ^
   src\indicators\fiv_ts\dsl\DslMath.cpp ^
   src\indicators\fiv_ts\dsl\DslTable.cpp ^
   src\indicators\fiv_ts\dsl\DslTrend.cpp ^
   src\indicators\fiv_ts\fiv_ts_max.cpp ^
   src\indicators\fiv_ts\fiv_ts_min.cpp ^
   tests\dsl_eval_test.cpp ^
   -o build\bin\dsl_eval_test_gcc.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] gcc build failed & exit /b %RC% )
echo [OK] dsl_eval_test_gcc.exe generated
