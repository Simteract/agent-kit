@echo off
rem Double-click this file to install the agent team kit.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
pause
