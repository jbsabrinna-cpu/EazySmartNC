@echo off
setlocal
cd /d D:\EazyNC\tools\boucle_test
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc boucle_test.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:boucle_test.exe > build.log 2>&1
copy /Y D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.dll . >nul
copy /Y C:\cncm\CentroidAPI.dll . >nul
ping -n 3 127.0.0.1 >nul
boucle_test.exe
