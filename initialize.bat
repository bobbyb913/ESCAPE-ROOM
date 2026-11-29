@echo off
setlocal
cd /d "%~dp0"

netstat -ano -p tcp | findstr /r /c:":8000 .*LISTENING" >nul
if not errorlevel 1 (
  echo Port 8000 is already in use. Close the other server and try again.
  pause
  exit /b 1
)

start "Python HTTP Server" cmd /k "py -m http.server 8000 --bind 127.0.0.1"

for /l %%i in (1,1,20) do (
  curl.exe --silent --fail --output NUL http://127.0.0.1:8000/ >nul 2>nul
  if not errorlevel 1 goto :server_ready
  timeout /t 1 /nobreak >nul
)

echo The local server did not become ready. Check the Python server window.
pause
exit /b 1

:server_ready
start "" chrome --profile-directory="Profile 1" http://127.0.0.1:8000

exit
