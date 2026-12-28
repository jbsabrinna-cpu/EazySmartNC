@echo off
rem ============================================================================
rem  EazySmartNC : installe le PLC EazyNC (jog par le PLC, 3 avances, manivelle
rem  tournee 3D ROT) sur une carte Centroid ACORN, CNC12 v5.42.10 fraisage (C:\cncm)
rem  ou Router (C:\cncr). Le dossier de CNC12 peut etre donne en parametre.
rem  Installs the EazyNC PLC on a Centroid ACORN, CNC12 v5.42.10 mill (C:\cncm)
rem  or Router (C:\cncr). The CNC12 folder can be given as a parameter.
rem  - sauvegarde d'abord le PLC en place / backs up the current PLC first
rem  - ne remplace mpu.plc que si la compilation reussit
rem    replaces mpu.plc only if the compilation succeeds
rem  Lire LISEZMOI_PLC.txt avant ! / Read LISEZMOI_PLC.txt first!
rem ============================================================================
setlocal
set "ICI=%~dp0"
set "C=%~1"
rem 2e parametre : securite (Depart protege, broche MDI, Stop : defaut) ou complet (+ jog 3D ROT)
rem 2nd parameter: securite (protected Cycle Start, MDI spindle, Stop: default) or complet (+ 3D ROT jog)
set "MOD=acorn_mill_plc_eazync_securite.src"
if /i "%~2"=="complet" set "MOD=acorn_mill_plc_eazync.src"
if "%C%"=="" if exist "C:\cncm\cncm.exe" set "C=C:\cncm"
if "%C%"=="" if exist "C:\cncr\cncr.exe" set "C=C:\cncr"
if "%C%"=="" set "C=C:\cncm"
set "S=%C%\sauvegarde_plc_eazync"
if not exist "%C%\mpucomp.exe" (
  echo CNC12 introuvable dans %C% / CNC12 not found in %C%
  pause & exit /b 1
)
rem Fraisage : acorn_mill_plc.src + cncm.exe ; Router : acorn_router_plc.src + cncr.exe
rem (meme PLC d'origine hors zones du Wizard / same stock PLC outside the Wizard regions)
set "P="
if exist "%C%\acorn_mill_plc.src" if exist "%C%\cncm.exe" (
  set "P=mill"
  set "X=cncm.exe"
)
if exist "%C%\acorn_router_plc.src" if exist "%C%\cncr.exe" (
  set "P=router"
  set "X=cncr.exe"
)
if "%P%"=="" (
  echo Pas de acorn_mill_plc.src ni acorn_router_plc.src dans %C% : ce PLC est pour l'Acorn fraisage ou Router.
  echo No acorn_mill_plc.src or acorn_router_plc.src in %C%: this PLC is for the Acorn mill or router.
  pause & exit /b 1
)
set "SRC=acorn_%P%_plc.src"
set "EZ=acorn_%P%_plc_eazync.src"
echo CNC12 : %C%  (%SRC%)  -  PLC EazySmartNC : %MOD%
tasklist /fi "imagename eq %X%" | find /i "%X%" >nul
if not errorlevel 1 (
  echo Ferme CNC12 d'abord. / Close CNC12 first.
  pause & exit /b 1
)
if not exist "%S%\mpu.plc" (
  echo Sauvegarde du PLC en place dans %S% / Backing up the current PLC
  mkdir "%S%" 2>nul
  for %%f in (%SRC% mpu.plc mpu.sym mpu.dbg plc.map xplc.sym plcmsg.txt) do copy /y "%C%\%%f" "%S%\" >nul
) else (
  echo Sauvegarde deja faite : %S% / Backup already there
)
rem Le PLC EazyNC garde le cablage de CETTE machine : entrees, sorties et config
rem du Wizard sont reprises de son acorn_mill_plc.src / acorn_router_plc.src (seul le bloc EazyNC change).
rem The EazyNC PLC keeps THIS machine's wiring (Wizard inputs, outputs, config).
powershell -NoProfile -ExecutionPolicy Bypass -File "%ICI%fusion_plc_eazync.ps1" "%C%\%SRC%" "%ICI%%MOD%" "%C%\%EZ%"
if errorlevel 2 goto pasorigine
if errorlevel 1 goto echec
goto compiler
:pasorigine
color 6F
echo.
echo  ATTENTION : ton %SRC% n'est pas celui de CNC12 v5.42.10 d'origine
echo  (autre version de CNC12, ou PLC deja modifie a la main). Ton cablage est garde,
echo  mais tes modifications hors Wizard seraient perdues. Mieux vaut NE PAS continuer.
echo  WARNING: your %SRC% is not the stock CNC12 v5.42.10 one.
echo  Your wiring is kept, but manual changes would be lost. Better NOT to continue.
echo.
choice /c ON /m "Continuer quand meme ? / Continue anyway? (O = oui/yes, N = non/no)"
if errorlevel 2 (
  del /q "%C%\%EZ%" 2>nul
  exit /b 1
)
color 07
:compiler
cd /d "%C%"
if exist mpu_eazync.plc del /q mpu_eazync.plc
mpucomp.exe %EZ% mpu_eazync.plc > "%S%\compile_log.txt" 2>&1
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
