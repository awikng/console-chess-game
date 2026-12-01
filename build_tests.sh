#!/bin/sh
# Builds and runs the automated tests (Linux / macOS / Git Bash).
set -e
g++ -std=c++17 -Wall -Wextra -O2 -I. -o run_tests tests/*.cpp Bishop.cpp Board.cpp Console.cpp FileException.cpp FileManager.cpp Game.cpp InvalidInputException.cpp InvalidMoveException.cpp King.cpp Knight.cpp Move.cpp Pawn.cpp Piece.cpp Player.cpp Position.cpp Queen.cpp Rook.cpp 
./run_tests
