@echo off
setlocal
cd /d %~dp0\..
echo Running ZmqTest...
build\bin\ZmqTest.exe
