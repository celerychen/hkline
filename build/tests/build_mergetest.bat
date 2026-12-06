@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set "PA=C:\Users\Administrator\miniconda3\Lib\site-packages\pyarrow"
set "INCS=/I src /I src\data /I src\core /I src\indicators\fiv_ts"
pushd "%~dp0..\.."
mkdir build\obj\main 2>nul
mkdir build\bin 2>nul
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /c src\platform\win\FsWin32.cpp /Fo:build\obj\main\fs_m.obj
if errorlevel 1 ( echo FS_FAIL & popd & exit /b 1 )
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /c src\data\AdjustFactorStore.cpp /Fo:build\obj\main\af.obj
if errorlevel 1 ( echo AF_FAIL & popd & exit /b 1 )
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /c src\data\min_line.cpp /Fo:build\obj\main\ml.obj
if errorlevel 1 ( echo ML_FAIL & popd & exit /b 1 )
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /c src\data\min_cache.cpp /Fo:build\obj\main\mc.obj
if errorlevel 1 ( echo MC_FAIL & popd & exit /b 1 )
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /c build\tests\test_merge.cpp /Fo:build\obj\main\tm.obj
if errorlevel 1 ( echo TM_FAIL & popd & exit /b 1 )
cl /nologo /std:c++20 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /D_CRT_SECURE_NO_WARNINGS %INCS% /I "%PA%\include" /c src\data\min_parquet.cpp /Fo:build\obj\main\min_parquet.obj
if errorlevel 1 ( echo MP_FAIL & popd & exit /b 1 )
cl /nologo /std:c++17 /EHsc /O2 /MD build\obj\main\tm.obj build\obj\main\mc.obj build\obj\main\ml.obj build\obj\main\af.obj build\obj\main\fs_m.obj build\obj\main\min_parquet.obj /Fe:build\bin\test_merge.exe /link /LIBPATH:"%PA%" arrow.lib parquet.lib ole32.lib shell32.lib uuid.lib
if errorlevel 1 ( echo LINK_FAIL & popd & exit /b 1 )
popd
echo === case 1: synthetic lc1 with 2026-11-11 ===
build\bin\test_merge.exe D:\BaiduNetdiskDownload\1min_by_symbol C:\new_tdx64_reversed\build\tests\vipdoc_test sz000001
echo === case 2: real vipdoc (no newer data) ===
build\bin\test_merge.exe D:\BaiduNetdiskDownload\1min_by_symbol C:\new_tdx64\vipdoc sz000001
