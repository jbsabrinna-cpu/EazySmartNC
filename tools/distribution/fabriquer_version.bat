@echo off
rem ════════════════════════════════════════════════════════════════════
rem  EazyNC : fabrique une version Release à distribuer (dossier + .zip)
rem  Usage : fabriquer_version.bat  [nom]      (nom par défaut : EazyNC)
rem  Résultat : D:\EazyNC\dist\<nom>\  et  D:\EazyNC\dist\<nom>.zip
rem ════════════════════════════════════════════════════════════════════
setlocal EnableExtensions
set "ROOT=D:\EazyNC"
set "NOM=%~1"
if "%NOM%"=="" set "NOM=EazyNC"
set "OUT=%ROOT%\build\release-dist"
set "PKG=%ROOT%\dist\%NOM%"
set "VS=C:\Program Files\Microsoft Visual Studio\18\Community"
set "QT=C:\Qt\6.8.3\msvc2022_64\bin"
set "JOM=C:\Qt\Tools\QtCreator\bin\jom\jom.exe"

echo === Environnement Visual Studio
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || goto erreur

echo === 1/5  CentroidWrapper en Release
"%VS%\MSBuild\Current\Bin\amd64\MSBuild.exe" "%ROOT%\CentroidWrapper\CentroidWrapper.sln" /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo || goto erreur

echo === 2/5  EazyNC en Release (avec OpenCASCADE et l'API Centroid)
if not exist "%OUT%" mkdir "%OUT%"
pushd "%OUT%"
"%QT%\qmake.exe" "%ROOT%\EazyNC.pro" -spec win32-msvc "CONFIG+=release" "CONFIG-=debug" "CONFIG-=debug_and_release" "CONFIG+=WITH_OCC" || goto erreur
"%JOM%" || goto erreur
popd

echo === 3/5  Dossier %PKG%
if exist "%PKG%" rmdir /s /q "%PKG%"
mkdir "%PKG%"
set "EXE=%OUT%\EazyNC.exe"
if not exist "%EXE%" set "EXE=%OUT%\release\EazyNC.exe"
copy /Y "%EXE%" "%PKG%\" || goto erreur
copy /Y "%OUT%\release\*.dll" "%PKG%\" >nul
"%QT%\windeployqt.exe" --release --translations fr --no-system-d3d-compiler "%PKG%\EazyNC.exe" || goto erreur
rem runtime Visual C++ (pas besoin d'installer le redistribuable)
for /d %%d in ("%VCToolsRedistDir%x64\Microsoft.VC*.CRT") do copy /Y "%%d\*.dll" "%PKG%\" >nul

echo === 4/5  Fichiers d'EazyNC
rem Pas de TNC640Global.ttf : police Heidenhain, non distribuable (EazyNC prend une police de remplacement)
mkdir "%PKG%\lang"
copy /Y "%ROOT%\eazync.msg" "%PKG%\lang\" >nul
copy /Y "%ROOT%\LICENSE" "%PKG%\LICENSE.txt" >nul
mkdir "%PKG%\machines\Exemple-routeur"
copy /Y "%ROOT%\machines\Exemple-routeur\machine.json" "%PKG%\machines\Exemple-routeur\" >nul
rem Pas de tools.json : la table d'outils du developpeur reste chez lui
rem Table d'outils d'exemple : copiee en tools.json au 1er lancement, seulement sans CNC12
copy /Y "%ROOT%\tools\distribution\tools-exemple.json" "%PKG%\" >nul
rem PLC EazySmartNC : installeur (securite impose au 1er lancement ; complet avec 3D ROT dans Configuration > CNC12)
mkdir "%PKG%\plc"
for %%f in (INSTALLER_PLC_EAZYNC.bat REMETTRE_PLC_ORIGINE.bat fusion_plc_eazync.ps1 acorn_mill_plc_eazync.src acorn_mill_plc_eazync_securite.src LISEZMOI_PLC.txt) do copy /Y "%ROOT%\plc\%%f" "%PKG%\plc\" >nul || goto erreur
if exist "%ROOT%\dist\fichiers_version\*.*" copy /Y "%ROOT%\dist\fichiers_version\*.*" "%PKG%\" >nul
rem Guides PDF, lanceur et notice du depot (tenus a jour) : ils remplacent ceux de dist\fichiers_version
copy /Y "%ROOT%\tools\distribution\fichiers_version\*.*" "%PKG%\" >nul
rem 29/12/2026 : guide complet FR + EN (fabrique dans dist)
for %%f in (EazySmartNC-Guide-complet-FR.pdf EazySmartNC-Complete-guide-EN.pdf) do if exist "%ROOT%\dist\%%f" copy /Y "%ROOT%\dist\%%f" "%PKG%\" >nul
rem Securite : jamais la police Heidenhain ni les reglages perso dans le paquet
for %%f in (TNC640Global.ttf tools.json origines.json) do if exist "%PKG%\%%f" del /q "%PKG%\%%f"

echo === 5/5  Archive %PKG%.zip
if exist "%PKG%.zip" del /q "%PKG%.zip"
powershell -NoProfile -Command "Compress-Archive -Path '%PKG%\*' -DestinationPath '%PKG%.zip' -CompressionLevel Optimal" || goto erreur

echo.
echo === TERMINE : %PKG%.zip
goto :eof

:erreur
echo.
echo !!! ERREUR : la fabrication s'est arretee (voir au-dessus)
exit /b 1
