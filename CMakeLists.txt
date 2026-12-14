cmake_minimum_required(VERSION 3.16)
project(kline_engine LANGUAGES CXX OBJCXX)

# /MD（动态 CRT）：Arrow DLL 为 /MD，/MT 与 /MD obj 不能混链
cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  # Arrow 26 的公开头文件使用 std::span，需要 C++20
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_OBJCXX_STANDARD 20)
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ============================================================
# 公共源（平台无关）
# ============================================================
set(KLINE_COMMON_SOURCES
  src/app/main.cpp src/app/AppState.cpp src/core/ChartView.cpp src/indicators/IndicatorCatalog.cpp
  src/features/IndicatorManager.cpp
  src/features/BacktestController.cpp
  src/backtest/BacktestView.cpp
  src/render/BacktestPanes.cpp src/ui/KeyboardWizard.cpp src/render/Painter.cpp
  src/data/AdjustFactorStore.cpp src/data/LocalDataLoader.cpp
  src/data/Blowfish.cpp src/data/CapitalStore.cpp src/features/CostDistribution.cpp
  src/core/DrawCommand.cpp src/render/Renderer.cpp
  src/core/kline_agg.cpp src/data/min_line.cpp src/data/min_cache.cpp src/data/min_parquet.cpp src/data/lc5_line.cpp
  src/data/RpsUniverse.cpp src/data/RpsEngine.cpp src/data/RpsCache.cpp src/data/MarketUpScore.cpp src/indicators/fiv_ts/fiv_ts_rps.cpp
  src/chan/chan_common.cpp src/chan/chan_config.cpp src/chan/chan_klc.cpp src/chan/chan_bi.cpp
  src/chan/chan_bilist.cpp src/chan/chan_klinelist.cpp src/chan/chan.cpp
  src/chan/chan_render.cpp src/chan/chan_manager.cpp
  src/formula/host/FormulaHost.cpp src/formula/host/FormulaDepCache.cpp
  src/formula/dsl/Lexer.cpp src/formula/dsl/Parser.cpp src/formula/dsl/Binder.cpp src/formula/dsl/Evaluator.cpp src/formula/dsl/UserFormula.cpp
  src/backtest/backtest.cpp src/backtest/metrics.cpp
  src/indicators/fiv_ts/csv.cpp src/indicators/fiv_ts/fiv_ts_indicator.cpp
  src/indicators/fiv_ts/fiv_ts_adapters.cpp src/indicators/fiv_ts/fiv_ts_atr.cpp
  src/indicators/fiv_ts/fiv_ts_boll.cpp src/indicators/fiv_ts/fiv_ts_chop.cpp
  src/indicators/fiv_ts/fiv_ts_dmi.cpp src/indicators/fiv_ts/fiv_ts_dmx.cpp src/indicators/fiv_ts/fiv_ts_donchian.cpp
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
  src/indicators/fiv_ts/dsl/DslSymbol.cpp src/indicators/fiv_ts/dsl/DslTrend.cpp
)

# ============================================================
# 平台后端
# ============================================================
if(WIN32)
  set(KLINE_PLATFORM_SOURCES
    src/platform/win/RendererD2D.cpp
    src/platform/win/BackendFactoryWin.cpp
    src/platform/win/WindowWin32.cpp
    src/platform/win/FsWin32.cpp
    src/ui/InputController.cpp
    src/ui/AppMenu.cpp
    src/ui/win/PerfPanelWin.cpp
    src/formula/FormulaManager.cpp
    src/data/TdxDayLoader.cpp
    src/data/SymbolIndex.cpp
    src/data/CapitalStore.cpp)
  set(KLINE_PLATFORM_LIBS d2d1 dwrite windowscodecs ole32 uuid shell32 user32 gdi32)
elseif(APPLE)
  set(KLINE_PLATFORM_SOURCES
    src/platform/mac/WindowCocoa.mm
    src/platform/mac/RendererCoreGraphics.mm
    src/platform/mac/FsPosix.mm
    src/platform/mac/BackendFactoryMac.cpp
    src/platform/mac/MacRenderProbe.mm
    src/ui/mac/InputControllerMac.cpp
    src/ui/mac/AppMenuMac.mm
    src/ui/mac/PerfPanelMac.mm
    src/formula/mac/FormulaManagerMac.mm
    src/data/mac/TdxDayLoaderMac.cpp
    src/data/mac/SymbolIndexMac.cpp)
  set(KLINE_PLATFORM_LIBS
    "-framework AppKit" "-framework Foundation"
    "-framework CoreGraphics" "-framework CoreText" "-framework ImageIO"
    iconv)
  execute_process(COMMAND python3 -c "import pyarrow; print(pyarrow.get_include()); print(pyarrow.get_library_dirs()[0])"
    OUTPUT_VARIABLE PYARROW_INFO OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
  string(REPLACE "\n" ";" PYARROW_INFO "${PYARROW_INFO}")
  list(LENGTH PYARROW_INFO PYARROW_INFO_LEN)
  if(PYARROW_INFO_LEN GREATER_EQUAL 2)
    list(GET PYARROW_INFO 0 PYARROW_INCLUDE)
    list(GET PYARROW_INFO 1 PYARROW_LIBDIR)
  endif()
else()
  message(FATAL_ERROR "Unsupported platform")
endif()

add_executable(kline ${KLINE_COMMON_SOURCES} ${KLINE_PLATFORM_SOURCES})

# 让程序在任何启动方式下（.app 包 / 软链 / 终端）都能回到工程目录找 database/ 与 formulas/
target_compile_definitions(kline PRIVATE KLINE_PROJECT_ROOT="${CMAKE_SOURCE_DIR}")

# 可执行文件与随附 DLL 统一输出到 build/bin（与 build/build.bat 约定一致）
set_target_properties(kline PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/bin")

target_include_directories(kline PRIVATE src src/app src/core src/data src/render src/ui src/features src/indicators src/formula src/backtest src/chan src/indicators/fiv_ts)
target_compile_definitions(kline PRIVATE UNICODE _UNICODE NOMINMAX _USE_MATH_DEFINES)

# min_parquet.cpp 用 Arrow C++（需 C++20）；其余 TU 保持 C++17
set_source_files_properties(src/data/min_parquet.cpp PROPERTIES CXX_STANDARD 20)
if(WIN32 AND MSVC)
  set(PYARROW_DIR "C:/Users/Administrator/miniconda3/Lib/site-packages/pyarrow")
  target_include_directories(kline PRIVATE "${PYARROW_DIR}/include")
  target_link_directories(kline PRIVATE "${PYARROW_DIR}")
  target_link_libraries(kline PRIVATE arrow parquet)
  # 随 exe 打包 Arrow DLL + 改名 msvcp140 + VC 运行库（便携）
  set(VCRT_DIR "C:/Users/Administrator/miniconda3/Library/bin")
  file(GLOB PYARROW_DLLS "${PYARROW_DIR}/*.dll")
  add_custom_command(TARGET kline POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy ${PYARROW_DLLS} "$<TARGET_FILE_DIR:kline>"
    COMMAND ${CMAKE_COMMAND} -E copy "${PYARROW_DIR}.libs/msvcp140-2a7008da6f9aae43c7a434835dcaf31e.dll" "$<TARGET_FILE_DIR:kline>"
    COMMAND ${CMAKE_COMMAND} -E copy "${VCRT_DIR}/vcruntime140.dll" "$<TARGET_FILE_DIR:kline>"
    COMMAND ${CMAKE_COMMAND} -E copy "${VCRT_DIR}/vcruntime140_1.dll" "$<TARGET_FILE_DIR:kline>"
    COMMAND ${CMAKE_COMMAND} -E copy "${VCRT_DIR}/msvcp140.dll" "$<TARGET_FILE_DIR:kline>"
    COMMAND ${CMAKE_COMMAND} -E copy "${VCRT_DIR}/concrt140.dll" "$<TARGET_FILE_DIR:kline>"
    COMMENT "Bundling Arrow DLLs + VC runtime")
endif()

if(WIN32)
  target_link_libraries(kline PRIVATE ${KLINE_PLATFORM_LIBS})
  if(MSVC)
    # /STACK:67108864：缠论递归在百万级 bar 上会溢出默认 1MB 栈（与 build.bat 对齐）
    target_link_options(kline PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup /STACK:67108864)
  else()
    # wWinMain + GUI 子系统；静态链接避免依赖同机上 ABI 不兼容的 libstdc++-6.dll
    target_link_options(kline PRIVATE -municode -mwindows -static-libstdc++ -static-libgcc)
  endif()
  set_target_properties(kline PROPERTIES WIN32_EXECUTABLE TRUE)
elseif(APPLE)
  if(NOT PYARROW_INCLUDE OR NOT PYARROW_LIBDIR)
    message(FATAL_ERROR "pyarrow not found; run: python3 -m pip install --user pyarrow -i https://pypi.tuna.tsinghua.edu.cn/simple")
  endif()
  file(GLOB ARROW_CORE_LIB "${PYARROW_LIBDIR}/libarrow.[0-9]*.dylib")
  file(GLOB PARQUET_CORE_LIB "${PYARROW_LIBDIR}/libparquet.[0-9]*.dylib")
  list(GET ARROW_CORE_LIB 0 ARROW_CORE_LIB)
  list(GET PARQUET_CORE_LIB 0 PARQUET_CORE_LIB)
  target_include_directories(kline PRIVATE "${PYARROW_INCLUDE}")
  target_link_libraries(kline PRIVATE "${ARROW_CORE_LIB}" "${PARQUET_CORE_LIB}")
  set_target_properties(kline PROPERTIES BUILD_RPATH "${PYARROW_LIBDIR}")
  target_link_libraries(kline PRIVATE ${KLINE_PLATFORM_LIBS})
endif()
