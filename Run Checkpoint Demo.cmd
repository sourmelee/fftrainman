@echo off
setlocal
cd /d "%~dp0"
if not exist "build-field\foundation\Release\fftrainman.exe" goto missing
if not exist "local\checkpoints\" mkdir "local\checkpoints"
if not exist "local\checkpoints\" goto failed
"build-field\foundation\Release\fftrainman.exe" --checkpoint-demo "local\checkpoints\weather-survey.ftc"
if errorlevel 1 goto failed
exit /b 0
:missing
echo Build FFTrainman in build-field first. See docs\trainman\BUILD.md.
:failed
pause
exit /b 1
