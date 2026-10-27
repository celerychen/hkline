@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -process "TdxW.exe" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript DecompileRange.java "C:/new_tdx64_reversed/decompiled_chipview" "14063c000" "140650000" < nul
echo EXIT=%errorlevel%
