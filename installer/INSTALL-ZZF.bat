@echo off
rem ZZF installer: see install-zzf.ps1 next to this file.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-zzf.ps1" %*
pause
