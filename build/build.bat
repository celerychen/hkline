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
if exist build\bin\kline.exe del /q build\bin\kline.exe
mkdir build\obj\main 2>nul
mkdir build\bin 2>nul

rem NOTE: /D_USE_MATH_DEFINES is required because the vendored indicator
rem library (src/indicators/fiv_ts/fiv_ts_ma_slope.cpp) uses M_PI, which is
rem not part of the Windows/MSVC standard headers.

rem Arrow C++（pyarrow 自带 头文件/导入库/DLL，无需下载）
set "PA=C:\Users\Administrator\miniconda3\Lib\site-packages\pyarrow"
set "VCRT=C:\Users\Administrator\miniconda3\Library\bin"

rem 头文件搜索路径：/I src 覆盖 path-style include（chan/… platform/… formula/dsl/… 等），
rem 其余 /I src\<模块> 覆盖跨模块 flat include（如 render 里 #include "AppState.h"）。
set "INCS=/I src /I src\app /I src\core /I src\data /I src\render /I src\ui /I src\features /I src\indicators /I src\formula /I src\backtest /I src\chan /I src\indicators\fiv_ts"

rem min_parquet.cpp 单独用 /std:c++20 编译（Arrow 23 头文件要求 C++20），
rem 其余 TU 仍 C++17；两者均 /MD，obj 混合链接进同一 exe。
cl /nologo /std:c++20 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /D_CRT_SECURE_NO_WARNINGS ^
   %INCS% /I "%PA%\include" ^
   /Fo:build\obj\main\min_parquet.obj /c src\data\min_parquet.cpp
if errorlevel 1 (
  echo [FAIL] min_parquet.cpp compile failed
  popd
  exit /b 1
)

   rem /MD = 动态链接 CRT。Arrow DLL 本身 /MD（依赖 vcruntime140/msvcp140），
   rem      /MT 与 /MD 的 obj 不能混链（LNK2038），故整机改 /MD；
   rem      便携性由构建后把 VC 运行库 DLL 随 exe 打包保证（见末尾 copy）。
   cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /D_USE_MATH_DEFINES ^
   %INCS% /Fo:build\obj\main\ ^
   src\app\main.cpp src\app\AppState.cpp ^
   src\ui\AppMenu.cpp src\ui\InputController.cpp src\ui\KeyboardWizard.cpp ^
   src\render\Painter.cpp src\render\Renderer.cpp ^
   src\core\ChartView.cpp src\core\DrawCommand.cpp src\core\kline_agg.cpp ^
   src\features\IndicatorManager.cpp src\features\CostDistribution.cpp ^
   src\indicators\IndicatorCatalog.cpp ^
   src\data\LocalDataLoader.cpp src\data\AdjustFactorStore.cpp src\data\TdxDayLoader.cpp src\data\SymbolIndex.cpp src\data\Blowfish.cpp src\data\CapitalStore.cpp src\data\min_line.cpp src\data\min_cache.cpp src\data\lc5_line.cpp ^
   src\platform\win\RendererD2D.cpp src\platform\win\BackendFactoryWin.cpp src\platform\win\WindowWin32.cpp src\platform\win\FsWin32.cpp ^
   src\chan\chan_common.cpp src\chan\chan_config.cpp src\chan\chan_klc.cpp src\chan\chan_bi.cpp ^
    src\chan\chan_bilist.cpp src\chan\chan_klinelist.cpp src\chan\chan.cpp src\chan\chan_render.cpp src\chan\chan_manager.cpp ^
   src\indicators\fiv_ts\csv.cpp src\indicators\fiv_ts\fiv_ts_indicator.cpp src\indicators\fiv_ts\fiv_ts_adapters.cpp ^
   src\indicators\fiv_ts\fiv_ts_atr.cpp src\indicators\fiv_ts\fiv_ts_boll.cpp src\indicators\fiv_ts\fiv_ts_chop.cpp ^
   src\indicators\fiv_ts\fiv_ts_dmi.cpp src\indicators\fiv_ts\fiv_ts_dmx.cpp src\indicators\fiv_ts\fiv_ts_donchian.cpp src\indicators\fiv_ts\fiv_ts_ema.cpp ^
   src\indicators\fiv_ts\fiv_ts_iir.cpp src\indicators\fiv_ts\fiv_ts_jma.cpp src\indicators\fiv_ts\fiv_ts_kdj.cpp ^
   src\indicators\fiv_ts\fiv_ts_ma.cpp src\indicators\fiv_ts\fiv_ts_ma_inverse.cpp src\indicators\fiv_ts\fiv_ts_ma_slope.cpp ^
   src\indicators\fiv_ts\fiv_ts_smoother.cpp ^
   src\indicators\fiv_ts\fiv_ts_macd.cpp src\indicators\fiv_ts\fiv_ts_max.cpp src\indicators\fiv_ts\fiv_ts_min.cpp ^
   src\indicators\fiv_ts\fiv_ts_one_euro.cpp src\indicators\fiv_ts\fiv_ts_rsi.cpp ^
   src\indicators\fiv_ts\fiv_ts_rsrs.cpp src\indicators\fiv_ts\fiv_ts_supertrend.cpp src\indicators\fiv_ts\fiv_ts_vol.cpp ^
   src\indicators\fiv_ts\fiv_ts_yz_volatility.cpp src\indicators\fiv_ts\fiv_ts_zigzag.cpp ^
   src\formula\host\FormulaHost.cpp src\formula\host\FormulaDepCache.cpp src\formula\FormulaManager.cpp ^
   src\backtest\backtest.cpp src\backtest\metrics.cpp ^
   src\formula\dsl\Lexer.cpp src\formula\dsl\Parser.cpp src\formula\dsl\Binder.cpp src\formula\dsl\Evaluator.cpp src\formula\dsl\UserFormula.cpp ^
   src\indicators\fiv_ts\dsl\DslOps.cpp src\indicators\fiv_ts\dsl\DslCond.cpp src\indicators\fiv_ts\dsl\DslMath.cpp ^
   src\indicators\fiv_ts\dsl\DslTable.cpp src\indicators\fiv_ts\dsl\DslTrend.cpp ^
   build\obj\main\min_parquet.obj ^
   /Fe:build\bin\kline.exe ^
   /link /STACK:67108864 /SUBSYSTEM:WINDOWS /LIBPATH:"%PA%" arrow.lib parquet.lib d2d1.lib dwrite.lib windowscodecs.lib ole32.lib uuid.lib shell32.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 (
  echo [FAIL] build failed
  exit /b %RC%
)

rem 打包运行库 DLL 到 exe 旁（build\bin），保证便携：Arrow DLL + 改名 msvcp140 + VC 运行库
set "ROOT=%~dp0.."
set "BIN=%ROOT%\build\bin"
copy /y "%PA%\*.dll" "%BIN%\" >nul
copy /y "%PA%.libs\*.dll" "%BIN%\" >nul
copy /y "%VCRT%\vcruntime140.dll" "%BIN%\" >nul
copy /y "%VCRT%\vcruntime140_1.dll" "%BIN%\" >nul
copy /y "%VCRT%\msvcp140.dll" "%BIN%\" >nul
copy /y "%VCRT%\concrt140.dll" "%BIN%\" >nul
echo [OK] build\bin\kline.exe generated (Arrow DLLs + VC runtime bundled to build\bin)
