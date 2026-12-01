@echo off
rem Builds chess_gui.exe, the graphical version, using raylib from MSYS2 (C:\msys64\ucrt64).
rem   gui\*.cpp      = the GUI classes (GuiGame, BoardView, PieceArt, Button, TextBox, Widget, Ui)
rem   engine files   = the SAME chess classes the console version uses (not main.cpp, Game.cpp, Console.cpp)
rem -static and -mwindows: one exe with no extra DLLs and no console window, so it runs on any
rem Windows 10/11 PC without MSYS2 (for example the projector laptop).
setlocal
set MSYS=C:\msys64\ucrt64
set PATH=%MSYS%\bin;%PATH%

g++ -std=c++17 -Wall -Wextra -O2 -static -mwindows -I. -I%MSYS%\include -o chess_gui.exe gui\*.cpp Position.cpp Piece.cpp Pawn.cpp Knight.cpp King.cpp Rook.cpp Bishop.cpp Queen.cpp Board.cpp Move.cpp Player.cpp FileManager.cpp InvalidMoveException.cpp InvalidInputException.cpp FileException.cpp -L%MSYS%\lib -lraylib -lglfw3 -lopengl32 -lgdi32 -lwinmm
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: chess_gui.exe
