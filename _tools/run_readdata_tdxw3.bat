@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -process "TdxW.exe" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript ReadData.java "1409a92f0,140984ae8,140984af0" < nul
echo EXIT=%errorlevel%
