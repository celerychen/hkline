@echo off
setlocal
set JAVA_HOME=D:\Android\jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:\ghidra
call "C:\ghidra\support\analyzeHeadless.bat" "C:\new_tdx64_reversed\_ghidra_proj" tdxchart ^
  -process "TDXCtrlMore100_x64.dll" ^
  -noanalysis ^
  -scriptPath "C:\new_tdx64_reversed\_tools" ^
  -postScript ExportFuncs.java "C:\new_tdx64_reversed\decompiled_barwidth2" "C:\new_tdx64_reversed\_tools\targets_barwidth2.txt" < nul
echo EXIT=%errorlevel%
