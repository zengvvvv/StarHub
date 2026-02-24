@echo off
setlocal
cd /d "%~dp0\.."

echo [Step] Kill running App.exe if any
taskkill /F /IM App.exe >nul 2>&1

echo [Step] Ensure modules.json exists
if not exist "quick\modules.json" (
  > "quick\modules.json" (
    echo {^"service_address^":^"tcp://localhost:15500^",^"modules^":[
    echo   {^"name^":^"TopicManagerModule^",^"priority^":^"P0^"},
    echo   {^"name^":^"StatusMonitorModule^",^"priority^":^"P2^"},
    echo   {^"name^":^"SubscriberModule^",^"priority^":^"P2^"},
    echo   {^"name^":^"ThreadPublisherModule^",^"priority^":^"P2^"}
    echo ]}
  )
)

echo [Step] Configure CMake (ENABLE_PUBSUB_ZMQ=ON, BUILD_THIRD=OFF)
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=OFF -DENABLE_PUBSUB_ZMQ=ON
if errorlevel 1 (
  echo [Error] CMake configure failed
  exit /b 1
)

echo [Step] Build
cmake --build build --config Release
if errorlevel 1 (
  echo [Warn] Build failed, try to run existing App.exe
)

echo [Step] Ensure libzmq.dll is available
if exist "build\third\zeromq\bin\libzmq.dll" (
  copy /Y "build\third\zeromq\bin\libzmq.dll" "build\bin\libzmq.dll" >nul
  copy /Y "build\third\zeromq\bin\libzmq.dll" "build\bin\modules\libzmq.dll" >nul
) else (
  echo [Warn] libzmq.dll not found in build\third\zeromq\bin
)

echo [Step] Update PATH and run App
set "PATH=%CD%\build\third\zeromq\bin;%PATH%"
echo [Run] build\bin\App.exe
"build\bin\App.exe"

endlocal
