@echo off
setlocal
cd /d "%~dp0"
rem Dumps in Scratchpads, rebuilt chapters in Rebuilt_Chapters (Title, Story select).
set "SP=..\Mobile\Scratchpads\Chapter1.sp"
set "JAR=..\Mobile\Final_Fantasy_Legends.jar"
if not exist "build-field\foundation\Release\fftrainman_game.exe" goto missing
if not exist "%SP%" goto nodata
if not exist "%JAR%" goto nodata
"build-field\foundation\Release\fftrainman_game.exe" --game "..\Mobile\Scratchpads" --game "..\Mobile\Rebuilt_Chapters" --jar "%JAR%" --saves "saves"
if errorlevel 1 pause
exit /b
:missing
echo Build FFTrainman with SDL2 in build-field first. See docs\trainman\BUILD.md.
pause
exit /b 1
:nodata
echo Your Chapter1.sp and Final_Fantasy_Legends.jar must be in ..\Mobile. See docs\trainman\TITLE_AND_SAVES.md.
pause
exit /b 1
