
# CLAUDE.md — Console Chess Game (OOP Lab Project)

## What this project is
A two-player console chess game in C++17 for the Object-Oriented Programming Lab, BSE-3A,
Bahria University H-11. Group: Muhammad Owais Khan (09-131252-055) and Haris Essa Khan (09-131252-023).
Lab Engineer: Engr. Saad Mazhar Khan. It will be demoed live on a projector and defended in a viva.

The approved proposal is the contract. **Every class, OOP concept, feature and file format listed
below was promised to the teacher. Do not rename, merge or drop any of them.** You may add things on top.

## Hard rules
- C++17, standard library only. No external libraries, no `using namespace std;` in headers.
- Must compile with BOTH: `g++ -std=c++17 -Wall -Wextra -o chess *.cpp` (Code::Blocks / Linux) and Visual Studio 2022.
- Related classes are grouped into one `.h` + one `.cpp`, all in the repo root (flat — easy to add to a VS /
  Code::Blocks project): `Position.h/.cpp` (Position, Move), `Pieces.h/.cpp` (Piece … Queen), `Bots.h/.cpp`
  (Opponent, LocalPlayer, Bot … HardBot), `Exceptions.h` (the 3 exceptions, header only), `Templates.h` (`History<T>`, `getInput<T>`,
  header only), and one file pair each for Board, Player, FileManager, Game, Console; `main.cpp`.
  `gui/` groups the same way: `Widgets.h/.cpp` (Widget, Button, TextBox), `Ui.h/.cpp` (Ui, PieceArt), BoardView,
  GuiGame, Platform, `Network.h/.cpp` (NetMessage, Protocol, Connection, NetworkPlayer). Each grouped file starts with a comment listing its classes; every class begins at a
  `// ====...` banner with its name. Keep new classes in this scheme.
- Code must be **student-readable**: short functions, clear names, no clever tricks, no lambdas-inside-lambdas,
  no smart-pointer gymnastics (the proposal promises raw `new`/`delete` + destructors).
- Every place an OOP concept from the table below is used gets a one-line comment starting with `// OOP:`
  (e.g. `// OOP: virtual inheritance — Queen gets only one copy of Piece`). The students search for these in the viva.
- The program must never crash on bad input. All bad input goes through the exception classes.
- After each phase: compile with zero warnings, run it, then make a git commit with a clear message.
- Never commit build output (`chess`, `chess.exe`, `*.o`, `.vs/`, `bin/`, `obj/`) — keep a `.gitignore`.

## Board coordinates
- `Position{row, col}`: row 0 = rank 1 (White's side), row 7 = rank 8; col 0 = file a, col 7 = file h.
- `"e2"` → `Position(1, 4)`. Invalid text like `"z9"`, `"e"`, `""` → throw `InvalidInputException`.

## Classes (14 main + 3 exceptions) — required
| Class | Responsibility | Relationship |
|---|---|---|
| `Position` | row/col, parse from `"e2"`, `toString()` | used by Piece and Move |
| `Piece` (abstract) | colour, position, symbol, `hasMoved`; pure virtual `isValidMove(Position from, Position to, const Board& b) const`, virtual `display()`, virtual destructor | base of all pieces |
| `Pawn`, `Knight`, `King` | own move rules | `: public Piece` |
| `Rook`, `Bishop` | straight / diagonal rules with clear-path check | `: virtual public Piece` |
| `Queen` | `Rook::isValidMove(...) \|\| Bishop::isValidMove(...)`; must override `display()`/symbol to resolve ambiguity; constructor must call `Piece(...)` directly (virtual base) | `: public Rook, public Bishop` |
| `Board` | 8x8 `Piece*` grid, setup, move/unmove, path checks, `isInCheck(colour)`, find king | composition: owns all pieces |
| `Move` | from, to, moved piece, captured piece, promotion, castling/en-passant flags, previous `hasMoved` | stored in History |
| `History<T>` | template stack: `push`, `pop`, `top`, `size`, `empty`, `getAll` | composition: part of Game |
| `Player` | name, colour, captured pieces, wins/losses/draws; `operator++` adds a win | association with Game |
| `Game` | menu, turns, commands, check/checkmate/stalemate, game end; `static int totalGames` | has Board, 2 Players, History<Move> |
| `FileManager` | save/load game, read/write leaderboard | used by Game |
| `InvalidMoveException`, `InvalidInputException`, `FileException` | clear `what()` messages | `: public std::exception` |

## OOP concepts — each must appear in real game logic exactly as promised
- Classes/objects; constructors (each piece sets colour/position; Board ctor places all 32 pieces).
- Destructors: Board deletes every Piece it owns — including captured pieces kept for undo. No leaks.
- Function overloading: `Board::movePiece(Position from, Position to)` and `Board::movePiece(const std::string& "e2e4")`.
- Function overriding: `isValidMove()` and `display()` in every piece class.
- Static members: `static int Piece::pieceCount` (++ in ctor, -- in dtor) and `static int Game::totalGames`.
- Friend: `operator<<` is a friend of Board; `Game` is a friend class of Board.
- Operator overloading: `==` / `!=` for Position, `<<` for Board and Piece, `++` on Player (adds a win).
- Single inheritance (Pawn, Knight, King), multiple inheritance (Queen), virtual inheritance (Rook, Bishop).
- Runtime polymorphism: board stores `Piece*`, calls `piece->isValidMove()`.
- Exception handling: the 3 custom exceptions, caught in Game so the loop continues.
- File handling: `savegame.txt`, `leaderboard.txt` with `ofstream` / `ifstream`.
- Templates: `History<T>` and `template <class T> T getInput(const std::string& prompt)` (safe cin, clears bad state).
- STL: `std::vector<Move>`, `std::vector<Piece*>`, `std::map<std::string, Player>` for the leaderboard,
  `std::sort()` for ranking, `std::find_if()` (e.g. finding the king or a player).

## Rules of chess to implement (the students are new to chess — be exact)
- Move legality = piece geometry + clear path (sliders) + not landing on own piece
  + **must not leave own king in check** (simulate move, test `isInCheck`, undo).
- Pawn: 1 forward to empty square; 2 forward from start rank if both squares empty; diagonal 1 to capture.
- Check: king attacked. Checkmate: in check and zero legal moves. Stalemate: not in check and zero legal moves (draw).
- Pawn promotion on last rank: ask Q/R/B/N (default Q on invalid input after re-asking).
- Castling (both sides): king and rook unmoved, squares between empty, king not in check,
  and king does not pass through or land on an attacked square.
- En passant: only immediately after the opponent's two-square pawn move.
- Undo must exactly restore: captured piece, promotion, castling rook, en-passant pawn, `hasMoved` flags, turn.

## Console UI (this is what gets judged on the projector — make it look great)
- Clear the screen each turn. Title banner. Board with rank numbers 8→1 on the left, files a–h below.
- Coloured squares (light/dark), white pieces and black pieces in distinct colours, last move's two squares highlighted,
  king's square in red when in check.
  - Windows: `SetConsoleTextAttribute` (as promised in the proposal). Elsewhere: ANSI escape codes. Wrap in `#ifdef _WIN32`.
  - Pieces as letters (Windows console + Unicode chess glyphs is unreliable): uppercase White, lowercase Black.
- Side panel or lines under the board: whose turn (player name + colour), captured pieces per player, material score,
  last move, "CHECK!" banner.
- In-game commands (case-insensitive): `e2 e4` or `e2e4` (move), `moves e2` (show that piece's legal targets marked on
  the board), `undo`, `history`, `save`, `resign`, `draw` (opponent must accept y/n), `help`, `menu`.
- Main menu: New Game, Load Game, Leaderboard, Exit. End-of-game screen shows the result and updates the leaderboard.

## Graphical version (extra, on top of the proposal) — SFML 2.6
- `gui/` holds the windowed version: `chess_gui.exe`, built by `build_gui.bat` with MSYS2 UCRT64 g++ and
  **SFML 2.6.1** (`mingw-w64-ucrt-x86_64-sfml`). Write SFML **2.x** API only (`window.pollEvent(event)`,
  `event.type == sf::Event::...`, `sf::FloatRect(left, top, w, h)`, `loadFromFile`), not SFML 3.
- Linked fully static (`-static -DSFML_STATIC`, `libsfml-*-s.a` + FreeType deps): the exe needs only Windows'
  own DLLs. Keep it that way so it runs on the demo laptop without MSYS2.
- It reuses the engine classes unchanged (Board, pieces, Move, History, Player, FileManager, Bot/EasyBot/
  MediumBot/HardBot). It never includes Game.cpp, Console.cpp or main.cpp. Root `g++ *.cpp` must still build only
  the console game.
- OOP in the GUI: `Widget : public sf::Drawable` (abstract), `Button`/`TextBox : public Widget` (all in `Widgets.h`),
  `BoardView : public sf::Drawable`; each overrides `draw(sf::RenderTarget&, sf::RenderStates) const`. Mark with `// OOP:`.
- Layout is a fixed 1000 x 680 canvas scaled by an `sf::View`; every mouse position goes through
  `window.mapPixelToCoords` so clicks stay right after resizing / maximising.
- Computer opponent: runs on `std::async` with its own `Board` copy (`copyPositionFrom`); the main loop polls the
  future each frame ("Computer is thinking..."), and the board and buttons are locked meanwhile. The computer's
  player names `EasyBot`/`MediumBot`/`HardBot` are reserved (refused at name entry, any letter case); a loaded
  save with exactly one of them resumes against that bot. Undo vs computer takes back two plies; it accepts a draw
  only if it is behind on material.
- Who decides the moves: abstract `Opponent` in `Bots.h` (`beginTurn`, `pollMove`, `movePlayed`, `cancelTurn`,
  `usesMouse`, `allowsUndo`, `describe`), with `LocalPlayer` and `Bot : public Opponent` next to it. GuiGame owns
  `Opponent* sides[2]` and treats every side the same way; mark with `// OOP:`.
- The GUI has no leaderboard screen or button (removed on request); it still records every finished game in
  `leaderboard.txt`, which the console game shows. The console leaderboard is the promised feature: keep it.
- Online play (GUI only), all in `gui/Network.h/.cpp`: `NetMessage`/`Protocol` (text lines `HELLO <name>`,
  `MOVE e2 e4 [Q]`, `RESIGN`, `DRAW_OFFER/ACCEPT/DECLINE`, `REMATCH/REMATCH_ACCEPT/REMATCH_DECLINE`), `Connection`
  (`sf::TcpListener`/`sf::TcpSocket`, port 53000, non-blocking; join connects on a `std::async` thread with a 5 s
  timeout) and `NetworkPlayer : public Opponent` (every received move is checked with `generateLegalMoves`; an
  illegal one closes the connection). Host plays White, joiner Black, colours swap on rematch. No undo/save/load
  online; a dropped connection shows "Opponent disconnected" and returns to the menu. `build_gui.bat` links
  `-lsfml-network-s`. `tests/test_network.cpp` is a separate test program (host + join on 127.0.0.1, port 53001)
  built by its own step in `build_tests.bat`, so the engine tests never need SFML.
- Assets: font DejaVu Sans in `assets/` with `assets/LICENSE-DejaVu.txt`, built into the exe via
  `gui/chess_gui.rc` (RCDATA) and read back in `gui/Platform.cpp` (the only file that includes `<windows.h>`).
  Pieces are our own shape drawings (`PieceArt`, in `gui/Ui.h`); no copyrighted sprite sets or fonts.
- Only free/open-source assets. Never commit `chess_gui.exe` or `*.o`.

## Files
`savegame.txt` (format promised in the proposal):
```
Owais Haris          <- white name, black name
WHITE                <- side to move
rnbqkbnr             <- rank 8 ... (8 lines, '.' = empty, uppercase = White)
...
RNBQKBNR             <- rank 1
e2 e4                <- move history, one per line; promotions as "e7 e8 Q"
```
Loading: rebuild the game by **replaying the move list from the starting position** (this restores castling rights,
en passant and undo history), then check the result matches the 8 board lines; mismatch, missing or broken file
→ `FileException` with a clear message, back to menu.

`leaderboard.txt`: one line per player `name wins losses draws`; read at start, written after every finished game,
shown sorted by wins. Names: one word (reject spaces at input, explain why).

Ship demo saves in `demo/` for the live demo, e.g. `demo/scholars_mate.txt` (one move from mate),
`demo/promotion.txt` (pawn about to promote), `demo/castling.txt`, `demo/stalemate.txt`. Load Game asks for a filename,
default `savegame.txt`.

## Testing
A separate `tests/` folder with its own `main` (not compiled into the game). Must include **perft** move-count checks:
- Start position: depth 1 = 20, 2 = 400, 3 = 8,902, 4 = 197,281.
- "Kiwipete" `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -`: depth 1 = 48, 2 = 2,039, 3 = 97,862.
  (A FEN loader may exist in tests only.)
Plus: invalid input strings, save → load round trip, undo of every special move, checkmate and stalemate positions.
Build: `g++ -std=c++17 -I.. -o run_tests tests/*.cpp <game .cpp files except main.cpp>`.
