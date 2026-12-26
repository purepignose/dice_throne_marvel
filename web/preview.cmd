@echo off
setlocal
cd /d "%~dp0"
if exist ".emsdk\python\3.13.3_64bit\python.exe" (
  ".emsdk\python\3.13.3_64bit\python.exe" preview.py
) else if exist "%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" (
  "%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" preview.py
) else (
  where py >nul 2>nul
  if errorlevel 1 (python preview.py) else (py -3 preview.py)
)
if errorlevel 1 pause
