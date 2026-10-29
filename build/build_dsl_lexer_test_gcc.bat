@echo off
setlocal

rem gcc build for DSL lexer self-test (dual-compile check: cl + gcc both required)
set "GCC_DIR=C:\winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64msvcrt-13.0.0-r1\mingw64\bin"
set "GXX=%GCC_DIR%\g++.exe"

if not exist "%GXX%" ( echo [ERROR] g++ not found & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\dsllex_gcc rmdir /s /q build\obj\dsllex_gcc
if exist build\bin\dsl_lexer_test_gcc.exe del /q build\bin\dsl_lexer_test_gcc.exe
mkdir build\obj\dsllex_gcc 2>nul
if not exist build\bin mkdir build\bin 2>nul

"%GXX%" -std=c++17 -O2 -static-libstdc++ -static-libgcc -I src ^
   src\dsl\Lexer.cpp ^
   tests\dsl_lexer_test.cpp ^
   -o build\bin\dsl_lexer_test_gcc.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] gcc build failed & exit /b %RC% )
echo [OK] dsl_lexer_test_gcc.exe generated
