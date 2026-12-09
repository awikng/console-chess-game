#!/bin/sh
# Builds and runs the automated tests (Linux / macOS / Git Bash).
set -e
g++ -std=c++17 -Wall -Wextra -O2 -I. -o run_tests tests/*.cpp Board.cpp Bots.cpp Console.cpp FileManager.cpp Game.cpp Pieces.cpp Player.cpp Position.cpp 
./run_tests
