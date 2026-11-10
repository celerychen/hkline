@echo off
rem ============================================================
rem gcc cross-compile check (paired with the MSVC build.bat).
rem
rem Two hard-won notes:
rem   1) -D_USE_MATH_DEFINES is required because the vendored indicator
rem      library (src/indicators/fiv_ts/fiv_ts_ma_slope.cpp) uses M_PI,
rem      which is not in the Windows standard headers.
rem   2) -static-libstdc++ -static-libgcc is required on this machine:
rem      C:\Users\Administrator\miniconda3\Library\mingw-w64\bin sits
rem      earlier on PATH and ships an ABI-incompatible libstdc++-6.dll,
rem      which makes the program segfault (exit 139) during static
rem      initialisation. Static linking avoids it entirely.
rem
rem NOTE: keep this file pure ASCII. cmd.exe parses .bat with cp936 and
rem non-ASCII bytes in comments break the command stream.
rem ============================================================
setlocal

set GXX=C:\winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64msvcrt-13.0.0-r1\mingw64\bin\g++.exe
if not exist "%GXX%" (
  echo [ERROR] g++ not found: %GXX%
  exit /b 1
)

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\gcc rmdir /s /q build\obj\gcc
if exist build\bin\kline_gcc.exe del /q build\bin\kline_gcc.exe
mkdir build\obj\gcc 2>nul
if not exist build\bin mkdir build\bin 2>nul

"%GXX%" -std=c++17 -O2 -Wall -municode -mwindows ^
  -DUNICODE -D_UNICODE -D_USE_MATH_DEFINES ^
  -static-libstdc++ -static-libgcc ^
  -I src -I src/chan -I src/indicators/fiv_ts ^
  src/main.cpp src/AppState.cpp src/ChartView.cpp src/Renderer.cpp src/LocalDataLoader.cpp ^
  src/DrawCommand.cpp src/IndicatorCatalog.cpp src/IndicatorManager.cpp src/KeyboardWizard.cpp ^
  src/Painter.cpp src/InputController.cpp src/AppMenu.cpp ^
  src/AdjustFactorStore.cpp src/TdxDayLoader.cpp src/SymbolIndex.cpp src/Blowfish.cpp src/CapitalStore.cpp src/CostDistribution.cpp ^
  src/chan/chan_common.cpp src/chan/chan_config.cpp src/chan/chan_klc.cpp src/chan/chan_bi.cpp ^
  src/chan/chan_bilist.cpp src/chan/chan_klinelist.cpp src/chan/chan.cpp src/chan/chan_render.cpp src/chan/chan_manager.cpp ^
  src/kline_agg.cpp src/min_line.cpp src/min_cache.cpp ^
  src/platform/win/RendererD2D.cpp src/platform/win/BackendFactoryWin.cpp src/platform/win/WindowWin32.cpp src/platform/win/FsWin32.cpp ^
  src/indicators/fiv_ts/csv.cpp src/indicators/fiv_ts/fiv_ts_indicator.cpp src/indicators/fiv_ts/fiv_ts_adapters.cpp ^
  src/indicators/fiv_ts/fiv_ts_atr.cpp src/indicators/fiv_ts/fiv_ts_boll.cpp src/indicators/fiv_ts/fiv_ts_chop.cpp ^
  src/indicators/fiv_ts/fiv_ts_dmx.cpp src/indicators/fiv_ts/fiv_ts_donchian.cpp src/indicators/fiv_ts/fiv_ts_ema.cpp ^
  src/indicators/fiv_ts/fiv_ts_iir.cpp src/indicators/fiv_ts/fiv_ts_jma.cpp src/indicators/fiv_ts/fiv_ts_kdj.cpp ^
  src/indicators/fiv_ts/fiv_ts_ma.cpp src/indicators/fiv_ts/fiv_ts_ma_inverse.cpp src/indicators/fiv_ts/fiv_ts_ma_slope.cpp ^
  src/indicators/fiv_ts/fiv_ts_smoother.cpp ^
  src/indicators/fiv_ts/fiv_ts_macd.cpp src/indicators/fiv_ts/fiv_ts_max.cpp src/indicators/fiv_ts/fiv_ts_min.cpp ^
  src/indicators/fiv_ts/fiv_ts_one_euro.cpp src/indicators/fiv_ts/fiv_ts_rsi.cpp ^
  src/indicators/fiv_ts/fiv_ts_rsrs.cpp src/indicators/fiv_ts/fiv_ts_supertrend.cpp src/indicators/fiv_ts/fiv_ts_vol.cpp ^
  src/indicators/fiv_ts/fiv_ts_yz_volatility.cpp src/indicators/fiv_ts/fiv_ts_zigzag.cpp ^
  src/formula_host/FormulaHost.cpp ^
  src/formula_host/FormulaDepCache.cpp ^
  src/FormulaManager.cpp ^
  src/dsl/Lexer.cpp src/dsl/Parser.cpp src/dsl/Binder.cpp src/dsl/Evaluator.cpp src/dsl/UserFormula.cpp ^
  src/indicators/fiv_ts/dsl/DslOps.cpp src/indicators/fiv_ts/dsl/DslCond.cpp src/indicators/fiv_ts/dsl/DslMath.cpp ^
  src/indicators/fiv_ts/dsl/DslTable.cpp src/indicators/fiv_ts/dsl/DslTrend.cpp ^
  -o build/bin/kline_gcc.exe ^
  -ld2d1 -ldwrite -lwindowscodecs -lole32 -luuid -lshell32 -luser32 -lgdi32

set RC=%errorlevel%
popd
if %RC% neq 0 (
  echo [FAIL] gcc build failed
  exit /b %RC%
)
echo [OK] kline_gcc.exe generated
