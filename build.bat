@echo off
rem Builds chess.exe with g++ (MinGW / Code::Blocks / MSYS2).
rem -static puts the C++ runtime inside chess.exe, so it also runs on a PC without MinGW (e.g. the demo laptop).
g++ -std=c++17 -Wall -Wextra -O2 -static -o chess.exe *.cpp
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: chess.exe
