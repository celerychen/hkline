@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -process "TdxW.exe" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript ReadData.java "140dad200,140dad204,140dad1e0,140dad270,140dad294,140bfe780,140bfe784,140bfe788,140bfe78c,140bfe790,140bfe794,140bfe798,140bfe79c,140bfe7a0,140bfe7a4,140bfe7a8,140bfe7ac" < nul
echo EXIT=%errorlevel%
