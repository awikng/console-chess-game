@echo off
rem Builds and runs the automated tests.
rem Step 1: the engine tests (tests\test_main.cpp, test_saveload.cpp, test_bots.cpp + every game .cpp
rem         except main.cpp). Standard C++ only: they never need SFML.
rem Step 2: the online play tests (tests\test_network.cpp + gui\Network.cpp). They need SFML's Network
rem         module from MSYS2, so they are built separately and skipped if SFML is not installed.
setlocal
cd /d "%~dp0"

g++ -std=c++17 -Wall -Wextra -O2 -static -I. -o run_tests.exe tests\test_main.cpp tests\test_saveload.cpp tests\test_bots.cpp Board.cpp Bots.cpp Console.cpp FileManager.cpp Game.cpp Pieces.cpp Player.cpp Position.cpp
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
.\run_tests.exe
set ENGINE_RESULT=%errorlevel%

set MSYS=C:\msys64\ucrt64
if not exist "%MSYS%\include\SFML\Network.hpp" (
    echo.
    echo Online play tests skipped: SFML was not found in %MSYS%.
    exit /b %ENGINE_RESULT%
)
echo.
set PATH=%MSYS%\bin;%PATH%
g++ -std=c++17 -Wall -Wextra -O2 -static -DSFML_STATIC -I. -I%MSYS%\include -o run_network_tests.exe tests\test_network.cpp gui\Network.cpp Board.cpp Bots.cpp Pieces.cpp Position.cpp -L%MSYS%\lib -lsfml-network-s -lsfml-system-s -lws2_32 -lwinmm
if errorlevel 1 (
    echo Online play tests: build FAILED.
    exit /b 1
)
.\run_network_tests.exe
if errorlevel 1 exit /b 1
exit /b %ENGINE_RESULT%
