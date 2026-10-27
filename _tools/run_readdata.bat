@echo off
setlocal
set JAVA_HOME=D:\Android\jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:\ghidra
call "C:\ghidra\support\analyzeHeadless.bat" "C:\new_tdx64_reversed\_ghidra_proj" tdxcalc ^
  -process "TCalc64.dll" ^
  -noanalysis ^
  -scriptPath "C:\new_tdx64_reversed\_tools" ^
  -postScript ReadData.java "1800eb760,1800eb768,1800eb780,1800eb7c0,1800eb9c8,1800eba00,1800eba08,1800eba10,1800eba18,1800eba20,1800eb804,1800eb6c8,1800eb734,180142038" < nul
echo EXIT=%errorlevel%
