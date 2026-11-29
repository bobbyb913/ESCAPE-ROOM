@echo off
cd /d "%~dp0"

start "Python HTTP Server" cmd /k "py -m http.server 8000"

start "" chrome --profile-directory="Profile 1" http://localhost:8000

exit
