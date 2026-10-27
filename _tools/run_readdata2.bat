@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxcalc ^
  -process "TCalc64.dll" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript ReadData.java "1800eb7f0,1800eb7f8,1800eb7fc,1800eb800,1800eb804,1800eb808,1800eb810,1800eb860,1800eb8f8,1800eb9c0,1800eba28,1800eb6f0" < nul
echo EXIT=%errorlevel%
