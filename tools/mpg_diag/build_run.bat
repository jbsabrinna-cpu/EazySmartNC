@echo off
setlocal
cd /d D:\EazyNC\tools\mpg_diag
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc /utf-8 mpg_diag.cpp /Fe:mpg_diag.exe > build.log 2>&1
if errorlevel 1 ( type build.log & exit /b 1 )
mpg_diag.exe 90
