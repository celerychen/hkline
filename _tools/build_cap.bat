@echo off
rem build verify_capital.exe (no UI deps: Blowfish + CapitalStore only)
setlocal
call "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Auxiliary/Build/vcvars64.bat" >nul
pushd "%~dp0\.."
if exist obj_cap rmdir /s /q obj_cap
if exist _tools\verify_capital.exe del /q _tools\verify_capital.exe
mkdir obj_cap 2>nul
cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DNOMINMAX /W4 /I src /Fo:obj_cap\ ^
   _tools\verify_capital.cpp src\Blowfish.cpp src\CapitalStore.cpp ^
   /Fe:_tools\verify_capital.exe ^
   /link /SUBSYSTEM:CONSOLE
set RC=%errorlevel%
popd
exit /b %RC%
