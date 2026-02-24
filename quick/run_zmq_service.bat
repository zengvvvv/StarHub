@echo off
setlocal
cd /d %~dp0\..
cmake -S . -B build -G "Ninja" -DBUILD_THIRD=ON
cmake --build build --config Release
copy /Y build\third\zeromq\bin\libzmq.dll build\bin\libzmq.dll
echo Starting TopicManagerService...
build\bin\TopicManagerService.exe
