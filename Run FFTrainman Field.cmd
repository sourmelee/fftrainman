@echo off
setlocal
cd /d "%~dp0"
if not exist "build-field\foundation\Release\fftrainman_field.exe" goto missing
if not exist "local\field\scene.ftf" goto missing
"build-field\foundation\Release\fftrainman_field.exe" --scene "local\field\scene.ftf"
if errorlevel 1 pause
exit /b
:missing
echo Build or local Mobile scene missing. See docs\trainman\FIELD_PROTOTYPE.md.
pause
exit /b 1
