@echo off
rem Converts the .glb models of the "models" folder, as models.json says. See README.md.
cd /d "%~dp0"
if not exist models mkdir models
set "RECOMP="
set /p "RECOMP=MHGU Recomp folder / Carpeta de MHGU Recomp: "
set "RECOMP=%RECOMP:"=%"
if not exist "%RECOMP%\data\romfs\nativeNX\arc\" (
  echo There is no game in "%RECOMP%\data". / No hay ningun juego en "%RECOMP%\data".
  pause
  exit /b 1
)
"%~dp0zzf-convert.exe" models "%RECOMP%\data\romfs\nativeNX\arc" converted models.json && echo The result is in the "converted" folder. / El resultado esta en la carpeta "converted".
pause
