@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
pushd "%~dp0"
if not exist "obj\PerformanceTests" mkdir "obj\PerformanceTests"
cl /nologo /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS /I"src" "tests\NuvioPerformanceTests.cpp" "src\NuvioApp.cpp" /Fo"obj\PerformanceTests\\" /Fe"obj\PerformanceTests\NuvioPerformanceTests.exe"
if errorlevel 1 exit /b 1
"obj\PerformanceTests\NuvioPerformanceTests.exe"
set RESULT=%ERRORLEVEL%
popd
exit /b %RESULT%