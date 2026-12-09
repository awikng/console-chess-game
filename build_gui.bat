@echo off
rem Builds chess_gui.exe, the graphical version, using SFML 2.6 from MSYS2 (C:\msys64\ucrt64).
rem   Install once in the MSYS2 UCRT64 shell:  pacman -S mingw-w64-ucrt-x86_64-sfml
rem   gui\*.cpp      = the GUI classes (GuiGame, BoardView, PieceArt, Button, TextBox, Widget, Ui)
rem   engine files   = the SAME chess classes the console version uses, plus the computer opponents
rem                    (everything except main.cpp, Game.cpp and Console.cpp)
rem -static, -DSFML_STATIC and the *-s SFML libraries: ONE exe with no extra DLLs, so it runs on any
rem Windows 10/11 PC without MSYS2 (for example the projector laptop). -mwindows: no console window.
rem windres turns gui\chess_gui.rc (the app icon and the two font files) into an object file that is
rem linked into the exe.
setlocal
cd /d "%~dp0"
set MSYS=C:\msys64\ucrt64
set PATH=%MSYS%\bin;%PATH%

windres gui\chess_gui.rc -O coff -o chess_gui_res.o
if errorlevel 1 (
    echo Build FAILED: could not compile the resources ^(icon and fonts^).
    exit /b 1
)

rem SFML first, then the libraries SFML itself needs (FreeType for text, OpenGL, Windows system libraries)
set SFML_LIBS=-lsfml-graphics-s -lsfml-window-s -lsfml-system-s -lopengl32 -lfreetype -lharfbuzz -lgraphite2 -lpng16 -lbz2 -lbrotlidec -lbrotlicommon -lz -lglib-2.0 -lintl -liconv -lpcre2-8 -lusp10 -lgdi32 -lrpcrt4 -ldwrite -lole32 -lwinmm -luser32 -ladvapi32 -lshlwapi -lws2_32

g++ -std=c++17 -Wall -Wextra -O2 -static -mwindows -DSFML_STATIC -I. -I%MSYS%\include -o chess_gui.exe gui\*.cpp chess_gui_res.o Position.cpp Piece.cpp Pawn.cpp Knight.cpp King.cpp Rook.cpp Bishop.cpp Queen.cpp Board.cpp Move.cpp Player.cpp FileManager.cpp InvalidMoveException.cpp InvalidInputException.cpp FileException.cpp Bot.cpp EasyBot.cpp MediumBot.cpp HardBot.cpp -L%MSYS%\lib %SFML_LIBS%
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: chess_gui.exe
