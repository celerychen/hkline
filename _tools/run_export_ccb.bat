@echo off
setlocal
call "C:/ghidra/support/analyzeHeadless.bat" "C:/new_tdx64_reversed/_ghidra_proj" tdxcalc ^
  -process TCalc64.dll -noanalysis -scriptPath "C:/new_tdx64_reversed/_tools" ^
  -postScript ExportCCalcBase.java "C:/new_tdx64_reversed/_tools/ccalcbase.txt" 18008f000 180093000 < nul
endlocal
