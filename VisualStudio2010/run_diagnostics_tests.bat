@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
pushd "%~dp0"
if not exist "obj\DiagnosticsTests" mkdir "obj\DiagnosticsTests"
cl /nologo /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS tests\NuvioDiagnosticsTests.cpp ThirdParty\x360-homebrew-libs\log\Log.cpp /Fo"obj\DiagnosticsTests\\" /Fe"obj\DiagnosticsTests\NuvioDiagnosticsTests.exe" /link ws2_32.lib
if errorlevel 1 exit /b 1
obj\DiagnosticsTests\NuvioDiagnosticsTests.exe
set RESULT=%ERRORLEVEL%
popd
exit /b %RESULT%