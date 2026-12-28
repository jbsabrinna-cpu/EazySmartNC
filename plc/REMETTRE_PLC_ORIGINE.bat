@echo off
rem EazySmartNC : remet le PLC sauvegarde par INSTALLER_PLC_EAZYNC.bat
rem Restores the PLC backed up by INSTALLER_PLC_EAZYNC.bat
set "C=%~1"
if "%C%"=="" if exist "C:\cncm\sauvegarde_plc_eazync\mpu.plc" set "C=C:\cncm"
if "%C%"=="" if exist "C:\cncr\sauvegarde_plc_eazync\mpu.plc" set "C=C:\cncr"
if "%C%"=="" set "C=C:\cncm"
set "S=%C%\sauvegarde_plc_eazync"
if not exist "%S%\mpu.plc" (
  echo Pas de sauvegarde dans %S% / No backup in %S%
  pause & exit /b 1
)
set "X=cncm.exe"
if exist "%C%\cncr.exe" set "X=cncr.exe"
tasklist /fi "imagename eq %X%" | find /i "%X%" >nul
if not errorlevel 1 (
  echo Ferme CNC12 d'abord. / Close CNC12 first.
  pause & exit /b 1
)
for %%f in (acorn_mill_plc.src acorn_router_plc.src mpu.plc mpu.sym mpu.dbg plc.map xplc.sym plcmsg.txt) do if exist "%S%\%%f" copy /y "%S%\%%f" "%C%\" >nul
echo.
echo PLC d'origine remis. Coupe la carte 30 s, remets-la, puis relance CNC12.
echo Original PLC restored. Power the board off for 30 s, back on, then start CNC12.
pause
