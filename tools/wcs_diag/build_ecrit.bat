@echo off
setlocal
cd /d D:\EazyNC\tools\wcs_diag
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc wcs_ecrit.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:wcs_ecrit.exe > build_ecrit.log 2>&1
echo compile termine
