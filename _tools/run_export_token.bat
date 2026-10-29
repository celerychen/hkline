@echo off
setlocal
call "C:\ghidra\support\analyzeHeadless.bat" "C:\new_tdx64_reversed\_ghidra_proj" tdxcalc ^
  -process TCalc64.dll -noanalysis -scriptPath "C:\new_tdx64_reversed\_tools" ^
  -postScript ExportTokenTable.java "C:\new_tdx64_reversed\_tools\token_table.txt" < nul
endlocal
