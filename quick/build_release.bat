@echo off
setlocal
cd /d "%~dp0\.."
echo [Build] Configure (Ninja, ENABLE_PUBSUB_ZMQ=ON, BUILD_THIRD=OFF)
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=OFF -DENABLE_PUBSUB_ZMQ=ON
if errorlevel 1 ( echo [Error] CMake configure failed & exit /b 1 )
echo [Build] Compile all
cmake --build build --config Release --target TopicManagerModule ThreadPublisherModule StatusMonitorModule SubscriberModule App
if errorlevel 1 ( echo [Error] Build failed & exit /b 1 )
echo [Build] Done
endlocal
