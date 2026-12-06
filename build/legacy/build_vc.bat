@echo off
setlocal
call "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Auxiliary/Build/vcvars64.bat" >nul
pushd "%~dp0.."
if exist build\obj\tests rmdir /s /q build\obj\tests
mkdir build\obj\tests 2>nul
if not exist build\bin mkdir build\bin 2>nul
cl /nologo /std:c++17 /EHsc /O2 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /D_USE_MATH_DEFINES ^
   /I src /I src\indicators\fiv_ts /Fo:build\obj\tests\ ^
   tests\verify_param_click.cpp src\AppState.cpp src\ChartView.cpp src\Renderer.cpp src\LocalDataLoader.cpp src\DrawCommand.cpp ^
   src\IndicatorCatalog.cpp src\IndicatorManager.cpp src\TdxDayLoader.cpp src\SymbolIndex.cpp src\Painter.cpp src\InputController.cpp src\KeyboardWizard.cpp src\AppMenu.cpp src\Blowfish.cpp src\CapitalStore.cpp ^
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
   /Fe:build\bin\verify_param_click.exe ^
   /link /SUBSYSTEM:CONSOLE d2d1.lib dwrite.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib
set RC=%errorlevel%
popd
exit /b %RC%
