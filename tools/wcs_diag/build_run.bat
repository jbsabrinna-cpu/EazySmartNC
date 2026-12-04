@echo off
cd /d D:\EazyNC\tools\wcs_diag
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /EHsc wcs_diag.cpp D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.lib /Fe:wcs_diag.exe > build.log 2>&1
copy /Y D:\EazyNC\CentroidWrapper\x64\Release\CentroidWrapper.dll . >nul
copy /Y C:\cncm\CentroidAPI.dll . >nul
wcs_diag.exe > resultat.txt 2>&1
echo FINI >> resultat.txt
