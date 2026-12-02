@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1
pushd "%~dp0"
if not exist "obj\AddonProbeTests" mkdir "obj\AddonProbeTests"
cl /nologo /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS /I"ThirdParty\Headers" tests\NuvioAddonProbeTests.cpp /Fo"obj\AddonProbeTests\\" /Fe"obj\AddonProbeTests\NuvioAddonProbeTests.exe"
if errorlevel 1 exit /b 1
obj\AddonProbeTests\NuvioAddonProbeTests.exe
set RESULT=%ERRORLEVEL%
popd
exit /b %RESULT%