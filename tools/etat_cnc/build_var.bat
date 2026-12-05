@echo off
setlocal
cd /d D:\EazyNC\tools\etat_cnc
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc imd_var.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:imd_var.exe > build_var.log 2>&1
echo compile termine
