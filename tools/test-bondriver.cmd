@echo off
setlocal
pushd "%~dp0.."
if not exist work mkdir work
call "%~dp0vcvars.cmd"
if errorlevel 1 exit /b 1
set "objects=work\bondriver-test-obj"
if not exist "%objects%" mkdir "%objects%"
set "flags=/nologo /EHsc /std:c++17 /MT /W4 /DUNICODE /D_UNICODE /Icommon /IBonDriver_BDA /Fo:%objects%\"
cl %flags% /WX tests\tuner-naming-test.cpp common\common.cpp /Fe:work\tuner-naming-test.exe
if errorlevel 1 exit /b 1
work\tuner-naming-test.exe
if errorlevel 1 exit /b 1
cl %flags% tests\ts-pipeline-test.cpp BonDriver_BDA\TSMF.cpp BonDriver_BDA\TS_BUFF.cpp common\common.cpp common\crc32.cpp /Fe:work\ts-pipeline-test.exe
if errorlevel 1 exit /b 1
work\ts-pipeline-test.exe
set testExit=%errorlevel%
popd
exit /b %testExit%
