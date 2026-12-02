@echo off
rem Builds and runs the automated tests (tests\*.cpp + every game .cpp except main.cpp).
g++ -std=c++17 -Wall -Wextra -O2 -static -I. -o run_tests.exe tests\test_main.cpp tests\test_saveload.cpp tests\test_bots.cpp Bishop.cpp Board.cpp Bot.cpp Console.cpp EasyBot.cpp FileException.cpp FileManager.cpp Game.cpp HardBot.cpp InvalidInputException.cpp InvalidMoveException.cpp King.cpp Knight.cpp MediumBot.cpp Move.cpp Pawn.cpp Piece.cpp Player.cpp Position.cpp Queen.cpp Rook.cpp
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
.\run_tests.exe
