@echo off
setlocal
cd /d "%~dp0"
if not exist "build-field\foundation\Release\fftrainman_survey.exe" goto missing
if not exist "local\checkpoints\" mkdir "local\checkpoints"
if not exist "local\checkpoints\" goto failed
"build-field\foundation\Release\fftrainman_survey.exe" "local\checkpoints\weather-survey.ftc"
if errorlevel 1 goto failed
exit /b 0
:missing
echo Build FFTrainman with SDL2 first. See docs\trainman\BUILD.md.
:failed
pause
exit /b 1
