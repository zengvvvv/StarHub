@echo off
setlocal
cd /d "%~dp0\.."

set BIN=%CD%\build\bin
set MOD=%BIN%\modules

echo [Pack] Prepare bin directory structure
if not exist "%BIN%" mkdir "%BIN%"
if not exist "%MOD%" mkdir "%MOD%"
if not exist "%BIN%\quick" mkdir "%BIN%\quick"

echo [Pack] Copy modules.json to bin\quick
if exist "quick\modules.json" (
  copy /Y "quick\modules.json" "%BIN%\quick\modules.json" >nul
) else (
  echo {"service_address":"tcp://localhost:15500","modules":[^{"name":"TopicManagerModule","priority":"P0"^},^{"name":"StatusMonitorModule","priority":"P2"^},^{"name":"SubscriberModule","priority":"P2"^},^{"name":"ThreadPublisherModule","priority":"P2"^}]} > "%BIN%\quick\modules.json"
)

echo [Pack] Ensure libzmq.dll present in bin and modules
if exist "%CD%\build\third\zeromq\bin\libzmq.dll" (
  copy /Y "%CD%\build\third\zeromq\bin\libzmq.dll" "%BIN%\libzmq.dll" >nul
  copy /Y "%CD%\build\third\zeromq\bin\libzmq.dll" "%MOD%\libzmq.dll" >nul
) else (
  echo [Warn] libzmq.dll not found under build\third\zeromq\bin
)

echo [Pack] Verify module DLLs
dir "%MOD%"

echo [Pack] Ready. Run: 
echo   set PATH=%%CD%%\build\third\zeromq\bin;%%PATH%%
echo   "%BIN%\App.exe"

endlocal
