@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set "PA=C:\Users\Administrator\miniconda3\Lib\site-packages\pyarrow"
set "INCS=/I src /I src\data /I src\core /I src\indicators\fiv_ts"
pushd "%~dp0..\.."
mkdir build\obj\main 2>nul
mkdir build\bin 2>nul
cl /nologo /std:c++17 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /I src /c src\platform\win\FsWin32.cpp /Fo:build\obj\main\fs_test.obj
if errorlevel 1 ( echo FS_FAIL & popd & exit /b 1 )
cl /nologo /std:c++20 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_USE_MATH_DEFINES /D_CRT_SECURE_NO_WARNINGS %INCS% /I "%PA%\include" /c src\data\min_parquet.cpp /Fo:build\obj\main\min_parquet.obj
if errorlevel 1 ( echo MP_FAIL & popd & exit /b 1 )
cl /nologo /std:c++20 /EHsc /O2 /MD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS %INCS% /I "%PA%\include" /c build\tests\test_minparquet.cpp /Fo:build\obj\main\test_min.obj
if errorlevel 1 ( echo TEST_COMPILE_FAIL & popd & exit /b 1 )
cl /nologo /std:c++20 /EHsc /O2 /MD build\obj\main\test_min.obj build\obj\main\min_parquet.obj build\obj\main\fs_test.obj /Fe:build\bin\test_min.exe /link /LIBPATH:"%PA%" arrow.lib parquet.lib ole32.lib shell32.lib uuid.lib
if errorlevel 1 ( echo LINK_FAIL & popd & exit /b 1 )
popd
echo === run sz000001 ===
build\bin\test_min.exe D:\BaiduNetdiskDownload\1min_by_symbol sz000001
echo EXIT=%errorlevel%
