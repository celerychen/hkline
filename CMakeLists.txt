cmake_minimum_required(VERSION 3.16)
project(kline_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ============================================================
# 公共源（平台无关）
# ============================================================
set(KLINE_COMMON_SOURCES
  src/main.cpp src/AppState.cpp src/ChartView.cpp src/IndicatorCatalog.cpp
  src/IndicatorManager.cpp src/KeyboardWizard.cpp src/Painter.cpp src/InputController.cpp
  src/AppMenu.cpp src/AdjustFactorStore.cpp src/TdxDayLoader.cpp src/LocalDataLoader.cpp src/SymbolIndex.cpp
  src/Blowfish.cpp src/CapitalStore.cpp src/CostDistribution.cpp
  src/DrawCommand.cpp src/Renderer.cpp
  src/kline_agg.cpp src/min_line.cpp src/min_cache.cpp
  src/chan/chan_common.cpp src/chan/chan_config.cpp src/chan/chan_klc.cpp src/chan/chan_bi.cpp
  src/chan/chan_bilist.cpp src/chan/chan_klinelist.cpp src/chan/chan.cpp
  src/chan/chan_render.cpp src/chan/chan_manager.cpp
  src/formula_host/FormulaHost.cpp src/formula_host/FormulaDepCache.cpp src/FormulaManager.cpp
  src/dsl/Lexer.cpp src/dsl/Parser.cpp src/dsl/Binder.cpp src/dsl/Evaluator.cpp src/dsl/UserFormula.cpp
  src/indicators/fiv_ts/csv.cpp src/indicators/fiv_ts/fiv_ts_indicator.cpp
  src/indicators/fiv_ts/fiv_ts_adapters.cpp src/indicators/fiv_ts/fiv_ts_atr.cpp
  src/indicators/fiv_ts/fiv_ts_boll.cpp src/indicators/fiv_ts/fiv_ts_chop.cpp
  src/indicators/fiv_ts/fiv_ts_dmx.cpp src/indicators/fiv_ts/fiv_ts_donchian.cpp
  src/indicators/fiv_ts/fiv_ts_ema.cpp src/indicators/fiv_ts/fiv_ts_iir.cpp
  src/indicators/fiv_ts/fiv_ts_jma.cpp src/indicators/fiv_ts/fiv_ts_kdj.cpp
  src/indicators/fiv_ts/fiv_ts_ma.cpp src/indicators/fiv_ts/fiv_ts_ma_inverse.cpp
  src/indicators/fiv_ts/fiv_ts_ma_slope.cpp src/indicators/fiv_ts/fiv_ts_smoother.cpp
  src/indicators/fiv_ts/fiv_ts_macd.cpp src/indicators/fiv_ts/fiv_ts_max.cpp
  src/indicators/fiv_ts/fiv_ts_min.cpp src/indicators/fiv_ts/fiv_ts_one_euro.cpp
  src/indicators/fiv_ts/fiv_ts_rsi.cpp src/indicators/fiv_ts/fiv_ts_rsrs.cpp
  src/indicators/fiv_ts/fiv_ts_supertrend.cpp src/indicators/fiv_ts/fiv_ts_vol.cpp
  src/indicators/fiv_ts/fiv_ts_yz_volatility.cpp src/indicators/fiv_ts/fiv_ts_zigzag.cpp
  src/indicators/fiv_ts/dsl/DslOps.cpp src/indicators/fiv_ts/dsl/DslCond.cpp
  src/indicators/fiv_ts/dsl/DslMath.cpp src/indicators/fiv_ts/dsl/DslTable.cpp
  src/indicators/fiv_ts/dsl/DslTrend.cpp
)

# ============================================================
# 平台后端
# ============================================================
if(WIN32)
  set(KLINE_PLATFORM_SOURCES
    src/platform/win/RendererD2D.cpp
    src/platform/win/BackendFactoryWin.cpp
    src/platform/win/WindowWin32.cpp
    src/platform/win/FsWin32.cpp)
  set(KLINE_PLATFORM_LIBS d2d1 dwrite windowscodecs ole32 uuid shell32 user32 gdi32)
elseif(APPLE)
  # 待实现（P5）：macOS 后端
  set(KLINE_PLATFORM_SOURCES
    src/platform/mac/WindowCocoa.mm
    src/platform/mac/RendererSkia.cpp
    src/platform/mac/FsPosix.cpp)
  set(KLINE_PLATFORM_LIBS "-framework Cocoa" "-framework CoreText" "-framework CoreGraphics" "-framework ImageIO")
else()
  message(FATAL_ERROR "Unsupported platform")
endif()

add_executable(kline ${KLINE_COMMON_SOURCES} ${KLINE_PLATFORM_SOURCES})

target_include_directories(kline PRIVATE src src/chan src/indicators/fiv_ts)
target_compile_definitions(kline PRIVATE UNICODE _UNICODE NOMINMAX _USE_MATH_DEFINES)

if(WIN32)
  target_link_libraries(kline PRIVATE ${KLINE_PLATFORM_LIBS})
  if(MSVC)
    target_link_options(kline PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup)
  else()
    # wWinMain + GUI 子系统；静态链接避免依赖同机上 ABI 不兼容的 libstdc++-6.dll
    target_link_options(kline PRIVATE -municode -mwindows -static-libstdc++ -static-libgcc)
  endif()
  set_target_properties(kline PROPERTIES WIN32_EXECUTABLE TRUE)
elseif(APPLE)
  target_link_libraries(kline PRIVATE ${KLINE_PLATFORM_LIBS})
endif()
