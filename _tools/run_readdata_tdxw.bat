@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxw ^
  -process "TdxW.exe" ^
  -noanalysis ^
  -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript ReadData.java "140a95f30,140984ab0,14097f0b4,14097f0b0,14097f0b8,1409ab100,140987428,1409a9478,140984aa8,1409ac370,140995228,14098b338,140a95f20,140a95f50,14097e61c,1409bee70,1409bee68,1409de670,140a55dc0" < nul
echo EXIT=%errorlevel%
