@echo off
rem build verify_capital.exe (no UI deps: Blowfish + CapitalStore only)
setlocal
call "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Auxiliary/Build/vcvars64.bat" >nul
pushd "%~dp0.."
if exist build\obj\cap rmdir /s /q build\obj\cap
if exist build\bin\verify_capital.exe del /q build\bin\verify_capital.exe
mkdir build\obj\cap 2>nul
if not exist build\bin mkdir build\bin 2>nul
cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DNOMINMAX /W4 /I src /Fo:build\obj\cap\ ^
   tests\verify_capital.cpp src\Blowfish.cpp src\CapitalStore.cpp ^
   /Fe:build\bin\verify_capital.exe ^
   /link /SUBSYSTEM:CONSOLE
set RC=%errorlevel%
popd
exit /b %RC%
