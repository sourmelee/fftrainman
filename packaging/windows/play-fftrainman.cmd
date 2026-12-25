@echo off
setlocal
rem FFTrainman release launcher. Put your own .sp chapters and
rem Final_Fantasy_Legends.jar in the "game" folder next to this file.
cd /d "%~dp0"
set "JAR=game\Final_Fantasy_Legends.jar"
if not exist "game\*.sp" goto nodata
if exist "%JAR%" (
  "fftrainman_game.exe" --game "game" --jar "%JAR%" --saves "saves" %*
) else (
  "fftrainman_game.exe" --game "game" --saves "saves" %*
)
if errorlevel 1 pause
exit /b
:nodata
echo Put your chapters (.sp) and Final_Fantasy_Legends.jar in the "game" folder next to this file.
echo FFTrainman includes no game files. See README-RELEASE.txt.
pause
exit /b 1
