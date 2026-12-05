@echo off
setlocal
cd /d D:\EazyNC\tools\etat_cnc
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc etat_cnc.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:etat_cnc.exe > build.log 2>&1
copy /Y D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.dll . >nul
copy /Y C:\cncm\CentroidAPI.dll . >nul
type build.log
echo compile termine
