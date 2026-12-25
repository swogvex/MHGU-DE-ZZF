@echo off
rem ZZF installer: see zzf-files\install-zzf.ps1.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0zzf-files\install-zzf.ps1" %*
pause
