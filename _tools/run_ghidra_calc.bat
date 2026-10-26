@echo off
setlocal
set JAVA_HOME=D:\Android\jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:\ghidra
call "C:\ghidra\support\analyzeHeadless.bat" "C:\new_tdx64_reversed\_ghidra_proj" tdxcalc ^
  -import "C:\new_tdx64\TCalc64.dll" ^
  -overwrite ^
  -scriptPath "C:\new_tdx64_reversed\_tools" ^
  -postScript ExportFuncs.java "C:\new_tdx64_reversed\decompiled_calc" "C:\new_tdx64_reversed\_tools\targets_calc.txt" < nul
echo EXIT=%errorlevel%
