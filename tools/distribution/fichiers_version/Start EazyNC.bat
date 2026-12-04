@echo off
rem EazyNC must use the CentroidAPI.dll of the CNC12 installed on this PC
rem (another CNC12 version shifts the API return codes).
if exist "C:\cncm\CentroidAPI.dll" copy /Y "C:\cncm\CentroidAPI.dll" "%~dp0CentroidAPI.dll" >nul
start "" /D "%~dp0" "%~dp0EazyNC.exe"
