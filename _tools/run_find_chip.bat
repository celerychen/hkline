@echo off
setlocal
set JAVA_HOME=D:\Android\jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:\ghidra
call "C:\ghidra\support\analyzeHeadless.bat" "C:\new_tdx64_reversed\_ghidra_proj" tdxcalc ^
  -process "TCalc64.dll" ^
  -noanalysis ^
  -scriptPath "C:\new_tdx64_reversed\_tools" ^
  -postScript FindStrings.java "C:\new_tdx64_reversed\decompiled_chip" "WINNER,COST,PPART,SSRP,ASR,COSTEX" < nul
echo EXIT=%errorlevel%
