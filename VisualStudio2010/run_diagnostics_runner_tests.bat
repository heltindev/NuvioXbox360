@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
pushd "%~dp0"
if not exist "obj\DiagnosticsRunnerTests" mkdir "obj\DiagnosticsRunnerTests"
cl /nologo /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS /I"ThirdParty\Headers" /I"ThirdParty\x360-homebrew-libs\video" /I"ThirdParty\x360-homebrew-libs\https" /I"ThirdParty\x360-homebrew-libs\log" tests\NuvioDiagnosticsRunnerTests.cpp src\NuvioDiagnostics.cpp ThirdParty\x360-homebrew-libs\log\Log.cpp /Fo"obj\DiagnosticsRunnerTests\\" /Fe"obj\DiagnosticsRunnerTests\NuvioDiagnosticsRunnerTests.exe" /link ws2_32.lib
if errorlevel 1 exit /b 1
obj\DiagnosticsRunnerTests\NuvioDiagnosticsRunnerTests.exe
set RESULT=%ERRORLEVEL%
popd
exit /b %RESULT%