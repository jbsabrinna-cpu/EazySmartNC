@echo off
setlocal
cd /d D:\EazyNC\tools\boucle_test
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc boucle_x3.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:boucle_x3.exe > build_x.log 2>&1
echo compile termine
