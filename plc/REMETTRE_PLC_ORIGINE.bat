@echo off
rem EazySmartNC : remet le PLC sauvegarde par INSTALLER_PLC_EAZYNC.bat
rem Restores the PLC backed up by INSTALLER_PLC_EAZYNC.bat
set "S=C:\cncm\sauvegarde_plc_eazync"
if not exist "%S%\mpu.plc" (
  echo Pas de sauvegarde dans %S% / No backup in %S%
  pause & exit /b 1
)
tasklist /fi "imagename eq cncm.exe" | find /i "cncm.exe" >nul
if not errorlevel 1 (
  echo Ferme CNC12 d'abord. / Close CNC12 first.
  pause & exit /b 1
)
for %%f in (acorn_mill_plc.src mpu.plc mpu.sym mpu.dbg plc.map xplc.sym plcmsg.txt) do copy /y "%S%\%%f" "C:\cncm\" >nul
echo.
echo PLC d'origine remis. Coupe la carte 30 s, remets-la, puis relance CNC12.
echo Original PLC restored. Power the board off for 30 s, back on, then start CNC12.
pause
