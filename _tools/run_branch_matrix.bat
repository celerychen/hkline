@echo off
setlocal
set JAVA_HOME=D:/Android/jdk-21.0.12.1+1
set GHIDRA_INSTALL_DIR=C:/ghidra
set GCC=C:/winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64msvcrt-13.0.0-r1/mingw64/bin/g++
set ROOT=C:/new_tdx64_reversed
set CPP=%ROOT%/src/reference_code/cpp

rem ---- 1) 编译修改版运行器 ----
if not exist "%ROOT%/_tools/refbin" mkdir "%ROOT%/_tools/refbin"
"%GCC%" -std=c++17 -O2 -D_USE_MATH_DEFINES -static-libstdc++ -static-libgcc ^
  -I "%ROOT%/src/indicators/fiv_ts" ^
  "%ROOT%/_tools/fiv_ts_run.cpp" "%ROOT%/src/indicators/fiv_ts/"*.cpp ^
  -o "%ROOT%/_tools/refbin/fiv_ts_run.exe" || exit /b 1

rem ---- 2) 跑分支矩阵 ----
if not exist "%CPP%/out_ext" mkdir "%CPP%/out_ext"
set RUN=%ROOT%/_tools/refbin/fiv_ts_run.exe
set SAMPLE=%CPP%/data/sample.csv

%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_MA.csv      window=14 ma_type=MA ma_period=9
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_EMA.csv     window=14 ma_type=EMA ma_period=9
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_IIR.csv     window=14 ma_type=IIR ma_period=9 ma_beta=0.25
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_IIR_b09.csv window=14 ma_type=IIR ma_period=9 ma_beta=0.09
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_OE.csv      window=14 ma_type=ONE_EURO ma_period=9 ma_beta=0.05
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_JMA.csv     window=14 ma_type=JMA ma_period=9 ma_phase=0
%RUN% CHOP      %SAMPLE% %CPP%/out_ext/CHOP_JMA_p50.csv window=14 ma_type=JMA ma_period=9 ma_phase=50

%RUN% DMX       %SAMPLE% %CPP%/out_ext/DMX_MA.csv        window=14 ma_type=MA
%RUN% DMX       %SAMPLE% %CPP%/out_ext/DMX_EMA.csv       window=14 ma_type=EMA
%RUN% DMX       %SAMPLE% %CPP%/out_ext/DMX_IIR.csv       window=14 ma_type=IIR ma_beta=0.25
%RUN% DMX       %SAMPLE% %CPP%/out_ext/DMX_OE.csv        window=14 ma_type=ONE_EURO ma_beta=0.05
%RUN% DMX       %SAMPLE% %CPP%/out_ext/DMX_JMA.csv       window=14 ma_type=JMA ma_phase=0

%RUN% MA_SLOPE  %SAMPLE% %CPP%/out_ext/SLOPE_MA.csv      periods=5,10,20,30,60 ma_type=MA beta=0.25
%RUN% MA_SLOPE  %SAMPLE% %CPP%/out_ext/SLOPE_EMA.csv     periods=5,10,20,30,60 ma_type=EMA beta=0.25
%RUN% MA_SLOPE  %SAMPLE% %CPP%/out_ext/SLOPE_IIR.csv     periods=5,10,20,30,60 ma_type=IIR beta=0.25
%RUN% MA_SLOPE  %SAMPLE% %CPP%/out_ext/SLOPE_OE.csv      periods=5,10,20,30,60 ma_type=ONE_EURO beta=0.05
%RUN% MA_SLOPE  %SAMPLE% %CPP%/out_ext/SLOPE_JMA.csv     periods=5,10,20,30,60 ma_type=JMA phase=0

%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_MA.csv      fast=12 slow=26 signal=9 ma_type=MA
%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_EMA.csv     fast=12 slow=26 signal=9 ma_type=EMA
%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_IIR.csv     fast=12 slow=26 signal=9 ma_type=IIR beta=0.25
%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_OE.csv      fast=12 slow=26 signal=9 ma_type=ONE_EURO beta=0.05
%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_JMA.csv     fast=12 slow=26 signal=9 ma_type=JMA phase=0
%RUN% MACD      %SAMPLE% %CPP%/out_ext/MACD_ATRNORM.csv fast=12 slow=26 signal=9 ma_type=EMA atr_norm=true atr_period=14

%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_MA.csv       ma_type=MA N=20 M=60 dist=GAUSS smooth=JMA
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_EMA.csv      ma_type=EMA N=20 M=60 dist=GAUSS smooth=JMA
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_IIR.csv      ma_type=IIR N=20 M=60 dist=GAUSS smooth=JMA beta=0.25
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_OE.csv       ma_type=ONE_EURO N=20 M=60 dist=GAUSS smooth=JMA beta=0.05
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_JMA.csv      ma_type=JMA N=20 M=60 dist=GAUSS smooth=JMA phase=0
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_SM_OE.csv    ma_type=MA N=20 M=60 dist=GAUSS smooth=ONE_EURO
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_SM_IIR.csv   ma_type=MA N=20 M=60 dist=GAUSS smooth=IIR
%RUN% MA_INVERSE %SAMPLE% %CPP%/out_ext/MAINV_SM_NONE.csv  ma_type=MA N=20 M=60 dist=GAUSS smooth=NONE

echo DONE
