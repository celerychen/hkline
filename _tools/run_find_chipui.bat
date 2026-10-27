@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -process "TdxW.exe" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript FindRefsByVa.java "C:/new_tdx64_reversed/decompiled_chipui" "140a55e48,140a55e68,140a55e88,140a55ea0,140a55eb8,140a55ec8,140a55ed8,140a55ef0" "0" < nul
echo EXIT=%errorlevel%
