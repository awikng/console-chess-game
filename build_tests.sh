#!/bin/sh
# Builds and runs the automated tests (Linux / macOS / Git Bash).
# Step 1: the engine tests (standard C++ only).
# Step 2: the online play tests, only if SFML's Network module is installed (pkg-config sfml-network).
set -e
g++ -std=c++17 -Wall -Wextra -O2 -I. -o run_tests tests/test_main.cpp tests/test_saveload.cpp tests/test_bots.cpp Board.cpp Bots.cpp Console.cpp FileManager.cpp Game.cpp Pieces.cpp Player.cpp Position.cpp
./run_tests

if pkg-config --exists sfml-network 2>/dev/null; then
    echo
    g++ -std=c++17 -Wall -Wextra -O2 -I. $(pkg-config --cflags sfml-network) -o run_network_tests tests/test_network.cpp gui/Network.cpp Board.cpp Bots.cpp Pieces.cpp Position.cpp $(pkg-config --libs sfml-network)
    ./run_network_tests
else
    echo
    echo "Online play tests skipped: SFML (sfml-network) was not found."
fi
