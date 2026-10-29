@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\dslparse rmdir /s /q build\obj\dslparse
if exist build\bin\dsl_parser_test.exe del /q build\bin\dsl_parser_test.exe
mkdir build\obj\dslparse 2>nul
if not exist build\bin mkdir build\bin 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /I src ^
   /Fo:build\obj\dslparse\ ^
   src\dsl\Lexer.cpp src\dsl\Parser.cpp ^
   tests\dsl_parser_test.cpp ^
   /Fe:build\bin\dsl_parser_test.exe

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] dsl_parser_test.exe generated
