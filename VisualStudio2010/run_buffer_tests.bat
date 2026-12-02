@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
pushd "%~dp0"
if not exist "obj\NativeTests" mkdir "obj\NativeTests"
cl /nologo /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS tests\NuvioBufferTests.cpp /Fo"obj\NativeTests\\" /Fe"obj\NativeTests\NuvioBufferTests.exe"
if errorlevel 1 exit /b 1
obj\NativeTests\NuvioBufferTests.exe
set RESULT=%ERRORLEVEL%
popd
exit /b %RESULT%
