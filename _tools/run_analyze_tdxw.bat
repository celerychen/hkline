@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -import "C:/new_tdx64/TdxW.exe" ^
  -scriptPath "C:/new_tdx64_reversed/_tools" < nul
echo EXIT=%errorlevel%
