@echo off
setlocal
if not exist "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
  echo [ERROR] vcvars64.bat not found
  exit /b 1
)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
  echo [ERROR] vcvars64 init failed
  exit /b 1
)

pushd "%~dp0.."

rem run from anywhere; paths are relative to the repo root (%~dp0..)
if exist build\obj\main rmdir /s /q build\obj\main
if exist kline.exe del /q kline.exe
mkdir build\obj\main 2>nul

rem NOTE: /D_USE_MATH_DEFINES is required because the vendored indicator
rem library (src/indicators/fiv_ts/fiv_ts_ma_slope.cpp) uses M_PI, which is
rem not part of the Windows/MSVC standard headers.
   rem /MT = 静态链接 C/C++ 运行库（CRT），使 kline.exe 不依赖 vcruntime140.dll/msvcp140.dll，
   rem      可直接拷到未装 VC 运行库的 Windows 电脑上运行（系统 DLL 之外无额外依赖）。
   cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /D_USE_MATH_DEFINES ^
   /I src /I src\chan /I src\indicators\fiv_ts /Fo:build\obj\main\ ^
   src\main.cpp src\AppState.cpp src\ChartView.cpp src\Renderer.cpp src\LocalDataLoader.cpp src\DrawCommand.cpp src\IndicatorCatalog.cpp ^
    src\IndicatorManager.cpp src\KeyboardWizard.cpp src\Painter.cpp src\InputController.cpp src\AppMenu.cpp src\AdjustFactorStore.cpp src\TdxDayLoader.cpp src\SymbolIndex.cpp src\Blowfish.cpp src\CapitalStore.cpp src\CostDistribution.cpp ^
    src\kline_agg.cpp src\min_line.cpp src\min_cache.cpp ^
    src\platform\win\RendererD2D.cpp src\platform\win\BackendFactoryWin.cpp src\platform\win\WindowWin32.cpp src\platform\win\FsWin32.cpp ^
    src\chan\chan_common.cpp src\chan\chan_config.cpp src\chan\chan_klc.cpp src\chan\chan_bi.cpp ^
    src\chan\chan_bilist.cpp src\chan\chan_klinelist.cpp src\chan\chan.cpp src\chan\chan_render.cpp src\chan\chan_manager.cpp ^
   src\indicators\fiv_ts\csv.cpp src\indicators\fiv_ts\fiv_ts_indicator.cpp src\indicators\fiv_ts\fiv_ts_adapters.cpp ^
   src\indicators\fiv_ts\fiv_ts_atr.cpp src\indicators\fiv_ts\fiv_ts_boll.cpp src\indicators\fiv_ts\fiv_ts_chop.cpp ^
   src\indicators\fiv_ts\fiv_ts_dmx.cpp src\indicators\fiv_ts\fiv_ts_donchian.cpp src\indicators\fiv_ts\fiv_ts_ema.cpp ^
   src\indicators\fiv_ts\fiv_ts_iir.cpp src\indicators\fiv_ts\fiv_ts_jma.cpp src\indicators\fiv_ts\fiv_ts_kdj.cpp ^
   src\indicators\fiv_ts\fiv_ts_ma.cpp src\indicators\fiv_ts\fiv_ts_ma_inverse.cpp src\indicators\fiv_ts\fiv_ts_ma_slope.cpp ^
   src\indicators\fiv_ts\fiv_ts_smoother.cpp ^
   src\indicators\fiv_ts\fiv_ts_macd.cpp src\indicators\fiv_ts\fiv_ts_max.cpp src\indicators\fiv_ts\fiv_ts_min.cpp ^
   src\indicators\fiv_ts\fiv_ts_one_euro.cpp src\indicators\fiv_ts\fiv_ts_rsi.cpp ^
   src\indicators\fiv_ts\fiv_ts_rsrs.cpp src\indicators\fiv_ts\fiv_ts_supertrend.cpp src\indicators\fiv_ts\fiv_ts_vol.cpp ^
   src\indicators\fiv_ts\fiv_ts_yz_volatility.cpp src\indicators\fiv_ts\fiv_ts_zigzag.cpp ^
   src\formula_host\FormulaHost.cpp ^
   src\formula_host\FormulaDepCache.cpp ^
   src\FormulaManager.cpp ^
   src\dsl\Lexer.cpp src\dsl\Parser.cpp src\dsl\Binder.cpp src\dsl\Evaluator.cpp src\dsl\UserFormula.cpp ^
   src\indicators\fiv_ts\dsl\DslOps.cpp src\indicators\fiv_ts\dsl\DslCond.cpp src\indicators\fiv_ts\dsl\DslMath.cpp ^
   src\indicators\fiv_ts\dsl\DslTable.cpp src\indicators\fiv_ts\dsl\DslTrend.cpp ^
   /Fe:kline.exe ^
   /link /SUBSYSTEM:WINDOWS d2d1.lib dwrite.lib windowscodecs.lib ole32.lib uuid.lib shell32.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 (
  echo [FAIL] build failed
  exit /b %RC%
)
echo [OK] kline.exe generated
