@echo off
setlocal
if not exist "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" (
  echo [ERROR] vcvars64.bat not found
  exit /b 1
)
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo [ERROR] vcvars64 init failed & exit /b 1 )

pushd "%~dp0.."

rem clean before rebuild
if exist build\obj\formula rmdir /s /q build\obj\formula
if exist build\bin\formula_test.exe del /q build\bin\formula_test.exe
mkdir build\obj\formula 2>nul
if not exist build\bin mkdir build\bin 2>nul

cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /I src ^
   /Fo:build\obj\formula\ ^
   src\formula\FormulaCore.cpp src\formula\FnMaMath.cpp src\formula\FnStat.cpp ^
   src\formula\FnRef.cpp src\formula\FnLogic.cpp src\formula\FnIndicator.cpp ^
   src\formula\DrawFunctions.cpp src\DrawCommand.cpp src\ChartView.cpp src\Renderer.cpp ^
   src\IndicatorCatalog.cpp src\Blowfish.cpp src\CapitalStore.cpp ^
   src\Indicator.cpp src\formula\FormulaSelfTest.cpp ^
   src\indicators\fiv_ts\csv.cpp src\indicators\fiv_ts\fiv_ts_indicator.cpp src\indicators\fiv_ts\fiv_ts_adapters.cpp ^
   src\indicators\fiv_ts\fiv_ts_atr.cpp src\indicators\fiv_ts\fiv_ts_boll.cpp src\indicators\fiv_ts\fiv_ts_chop.cpp ^
   src\indicators\fiv_ts\fiv_ts_dmx.cpp src\indicators\fiv_ts\fiv_ts_donchian.cpp src\indicators\fiv_ts\fiv_ts_ema.cpp ^
   src\indicators\fiv_ts\fiv_ts_iir.cpp src\indicators\fiv_ts\fiv_ts_jma.cpp src\indicators\fiv_ts\fiv_ts_kdj.cpp ^
   src\indicators\fiv_ts\fiv_ts_ma.cpp src\indicators\fiv_ts\fiv_ts_ma_inverse.cpp src\indicators\fiv_ts\fiv_ts_ma_slope.cpp ^
   src\indicators\fiv_ts\fiv_ts_smoother.cpp src\indicators\fiv_ts\fiv_ts_macd.cpp src\indicators\fiv_ts\fiv_ts_max.cpp ^
   src\indicators\fiv_ts\fiv_ts_min.cpp src\indicators\fiv_ts\fiv_ts_one_euro.cpp src\indicators\fiv_ts\fiv_ts_rsi.cpp ^
   src\indicators\fiv_ts\fiv_ts_rsrs.cpp src\indicators\fiv_ts\fiv_ts_supertrend.cpp src\indicators\fiv_ts\fiv_ts_vol.cpp ^
   src\indicators\fiv_ts\fiv_ts_yz_volatility.cpp src\indicators\fiv_ts\fiv_ts_zigzag.cpp ^
   /I src\indicators\fiv_ts ^
   /Fe:build\bin\formula_test.exe ^
   /link d2d1.lib dwrite.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib

set RC=%errorlevel%
popd
if %RC% neq 0 ( echo [FAIL] build failed & exit /b %RC% )
echo [OK] formula_test.exe generated
