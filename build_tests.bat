@echo off
rem Builds and runs the automated tests (tests\*.cpp + every game .cpp except main.cpp).
g++ -std=c++17 -Wall -Wextra -O2 -static -I. -o run_tests.exe tests\test_main.cpp tests\test_saveload.cpp tests\test_bots.cpp Board.cpp Bots.cpp Console.cpp FileManager.cpp Game.cpp Pieces.cpp Player.cpp Position.cpp
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
.\run_tests.exe
