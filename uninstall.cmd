@echo off
rem Double-click this file to remove the agent team kit skills.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
pause
