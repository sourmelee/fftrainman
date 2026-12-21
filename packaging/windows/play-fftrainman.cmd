@echo off
setlocal
rem FFTrainman release launcher. Put your own Chapter1.sp and
rem Final_Fantasy_Legends.jar in the "game" folder next to this file.
cd /d "%~dp0"
set "SP=game\Chapter1.sp"
set "JAR=game\Final_Fantasy_Legends.jar"
if not exist "%SP%" goto nodata
if exist "%JAR%" (
  "fftrainman_game.exe" --sp "%SP%" --jar "%JAR%" --saves "saves" %*
) else (
  "fftrainman_game.exe" --sp "%SP%" --saves "saves" %*
)
if errorlevel 1 pause
exit /b
:nodata
echo Put your Chapter1.sp (and Final_Fantasy_Legends.jar) in the "game" folder next to this file.
echo FFTrainman includes no game files. See README-RELEASE.txt.
pause
exit /b 1
