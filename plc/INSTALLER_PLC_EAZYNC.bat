@echo off
rem ============================================================================
rem  EazySmartNC : installe le PLC EazyNC (jog par le PLC, 3 avances, manivelle
rem  tournee 3D ROT) sur une carte Centroid ACORN en FRAISAGE (CNC12 v5.42.10).
rem  Installs the EazyNC PLC on a Centroid ACORN MILL (CNC12 v5.42.10).
rem  - sauvegarde d'abord le PLC en place / backs up the current PLC first
rem  - ne remplace mpu.plc que si la compilation reussit
rem    replaces mpu.plc only if the compilation succeeds
rem  Lire LISEZMOI_PLC.txt avant ! / Read LISEZMOI_PLC.txt first!
rem ============================================================================
setlocal
set "ICI=%~dp0"
set "C=C:\cncm"
set "S=C:\cncm\sauvegarde_plc_eazync"
if not exist "%C%\mpucomp.exe" (
  echo CNC12 introuvable dans C:\cncm / CNC12 not found in C:\cncm
  pause & exit /b 1
)
if not exist "%C%\acorn_mill_plc.src" (
  echo Pas de acorn_mill_plc.src : ce PLC est seulement pour l'Acorn en fraisage.
  echo No acorn_mill_plc.src: this PLC is for the Acorn mill only.
  pause & exit /b 1
)
tasklist /fi "imagename eq cncm.exe" | find /i "cncm.exe" >nul
if not errorlevel 1 (
  echo Ferme CNC12 d'abord. / Close CNC12 first.
  pause & exit /b 1
)
rem Le PLC EazyNC part du PLC d'origine de CNC12 v5.42.10 (Acorn mill)
certutil -hashfile "%C%\acorn_mill_plc.src" SHA256 | find /i "e4c1f54c2110ff824b0ba716dfc28db4a72fe41ad7acacfc50e21b9a205cd3c6" >nul
if errorlevel 1 (
  color 6F
  echo.
  echo  ATTENTION : ton acorn_mill_plc.src n'est pas celui de CNC12 v5.42.10 d'origine
  echo  (autre version de CNC12, ou PLC deja modifie). Le PLC EazyNC remplacerait
  echo  tes modifications. Il vaut mieux NE PAS continuer.
  echo  WARNING: your acorn_mill_plc.src is not the stock CNC12 v5.42.10 one.
  echo  The EazyNC PLC would replace your changes. Better NOT to continue.
  echo.
  choice /c ON /m "Continuer quand meme ? / Continue anyway? (O = oui/yes, N = non/no)"
  if errorlevel 2 exit /b 1
  color 07
)
if not exist "%S%\mpu.plc" (
  echo Sauvegarde du PLC en place dans %S% / Backing up the current PLC
  mkdir "%S%" 2>nul
  for %%f in (acorn_mill_plc.src mpu.plc mpu.sym mpu.dbg plc.map xplc.sym plcmsg.txt) do copy /y "%C%\%%f" "%S%\" >nul
) else (
  echo Sauvegarde deja faite : %S% / Backup already there
)
copy /y "%ICI%acorn_mill_plc_eazync.src" "%C%\" >nul || goto echec
cd /d "%C%"
if exist mpu_eazync.plc del /q mpu_eazync.plc
mpucomp.exe acorn_mill_plc_eazync.src mpu_eazync.plc > "%S%\compile_log.txt" 2>&1
findstr /C:"Compilation successful" "%S%\compile_log.txt" >nul || goto echec
if not exist mpu_eazync.plc goto echec
copy /y mpu_eazync.plc mpu.plc >nul || goto echec
color 2F
echo.
echo  ===========================================================
echo   PLC EAZYNC PRET / EAZYNC PLC READY
echo   COUPE LA CARTE ACORN, puis appuie sur une touche.
echo   POWER OFF THE ACORN BOARD, then press a key.
echo  ===========================================================
pause >nul
for /l %%i in (30,-1,1) do (
  echo   Carte coupee / board off : %%i s
  timeout /t 1 /nobreak >nul
)
color 0A
echo.
echo   REMETS LA CARTE et relance CNC12, puis EazyNC.
echo   POWER THE BOARD BACK ON and start CNC12, then EazyNC.
pause
exit /b 0
:echec
color 4F
echo.
type "%S%\compile_log.txt" 2>nul
echo.
echo ECHEC : le PLC en place N'A PAS ete remplace.
echo FAILED: the current PLC was NOT replaced.
pause
exit /b 1
