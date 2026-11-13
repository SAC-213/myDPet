@echo off

setlocal enabledelayedexpansion

if not exist build mkdir build
cd build

cmake ..

cmake --build . --config Release

cd ..
pause