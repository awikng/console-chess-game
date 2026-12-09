# Royal Chess

A two-player chess game for the console, written in C++17 for the Object-Oriented Programming Lab
(BSE-3A, Bahria University H-11).

**Group:** Muhammad Owais Khan (09-131252-055), Haris Essa Khan (09-131252-023)
**Lab Engineer:** Engr. Saad Mazhar Khan

It has all the rules of chess: check, checkmate, stalemate, castling, en passant and pawn promotion.
It also has undo, save/load, a leaderboard and a coloured board.
There is also a graphical version (`chess_gui.exe`, SFML) with a computer opponent (Easy / Medium / Hard).

---

## Building and running

### g++ (MinGW / MSYS2 / Linux)
```
g++ -std=c++17 -Wall -Wextra -o chess *.cpp
./chess
```
On Windows you can just double-click **`build.bat`**. It adds `-static`, so `chess.exe` also runs on a PC
that has no MinGW installed (for example the projector laptop).

### Code::Blocks
1. *File → New → Project → Console application (C++)*, then delete the `main.cpp` it creates.
2. *Project → Add files…* and add every `.h` and `.cpp` file in the **root folder** (do **not** add `tests/`).
3. *Settings → Compiler → Compiler flags*: tick **"Have g++ follow the C++17 ISO C++ language standard"**.
4. Build and run (F9).

### Visual Studio 2022
1. *Create a new project → Empty Project (C++)*.
2. Right-click *Source Files → Add → Existing Item…* and add every `.cpp` in the root folder.
   Add the `.h` files to *Header Files*. Do **not** add `tests/`.
3. *Project → Properties → C/C++ → Language → C++ Language Standard*: **ISO C++17**
   (Visual Studio uses C++14 by default, and the game needs C++17).
4. Copy the `demo` folder next to the project file so *Load Game* can find the demo saves. Then press Ctrl+F5.

---

## Graphical version (SFML)

There is also a windowed version played with the mouse, made with **SFML 2.6**. It uses the **same chess classes**
(Board, the pieces, Move, History, Player, FileManager and the Bots), so the rules and save files are shared with
the console game. The graphical version has no leaderboard screen, but its finished games are still added to
`leaderboard.txt`, so they show up in the console game's leaderboard.

**Build (Windows):** install SFML in the MSYS2 UCRT64 shell (`pacman -S mingw-w64-ucrt-x86_64-sfml`), then
double-click **`build_gui.bat`**. It makes **`chess_gui.exe`**. SFML is linked statically and the font is built
into the exe, so this one file runs on any Windows 10/11 PC without MSYS2. Copy the `demo` folder next to it for
the demo saves.

**Screens:**
- **Main menu:** Play with Friend, Play with Computer, Play Online, Load Game, Exit.
- **Play with Friend:** type both names (one word each, Tab switches box, Enter starts).
- **Play with Computer:** type your name, pick your colour (White or Black) and the level (Easy, Medium, Hard).
  The computer plays as `EasyBot`, `MediumBot` or `HardBot`. These names are reserved: a person cannot use them,
  so a loaded save always knows which player is the computer.
- **Game:** click a piece to see its legal moves (dots, or rings on pieces you can capture), then click a target.
  The last move is highlighted, and a King in check turns red. A pawn reaching the last rank opens a Q/R/B/N picker.
  The side panel shows the players, whose turn it is, captured pieces, the material lead, the move list
  (scroll with the mouse wheel) and the buttons **Undo, Save, Load, New Game, Resign, Draw**.
  The Load dialog has one-click buttons for the five demo games.
- **Against the computer:** while it thinks, the panel shows *"Computer is thinking..."* and the buttons wait. The
  window never freezes, because the computer thinks on a second thread (`std::async`) using its own copy of the
  board. **Undo** takes back the computer's reply and your move, so it is your turn again. **Draw**: the
  computer accepts only if it is behind on material. Loading a save that has a computer player continues the game
  against that computer.
- **Play Online:** two laptops play against each other over the network (see *Play online* below).
- **End:** shows the result (checkmate, stalemate, resignation, draw), with **Play Again** (online: **Rematch**)
  and **Main Menu**. The result is added to `leaderboard.txt` (computer players too).

The window can be resized or maximised (e.g. on a projector). Everything is drawn on a 1000 x 680 canvas that an
`sf::View` scales to fit, and every click is converted back to canvas coordinates, so clicks stay exact.

| GUI class (file in `gui/`) | Job |
|---|---|
| `Widget` (abstract, `Widgets.h`) | `: public sf::Drawable`. Base of all controls: pure virtual `handleEvent()`, and the inherited pure virtual `draw()` |
| `Button`, `TextBox` (`Widgets.h`) | `: public Widget`, override `handleEvent()` and `draw(sf::RenderTarget&, sf::RenderStates) const` |
| `BoardView` (`BoardView.h`) | `: public sf::Drawable`. Draws a `Board` (squares, coordinates, highlights, pieces) with `window.draw(boardView)` and turns clicks into squares |
| `PieceArt` (`Ui.h`) | draws our own pieces from simple shapes, once, into 12 textures at startup (static members, no image files) |
| `Ui` (`Ui.h`) | fonts, colours, text and rounded-panel helpers (static members) |
| `GuiGame` (`GuiGame.h`) | screens, dialogs and turns; owns a `Board`, a `History<Move>` and two `Opponent*` sides (who decides each side's moves), works with two `Player`s |
| `NetMessage`, `Protocol` (`Network.h`) | the online messages, one line of text each, written and read (`Protocol::parse`) |
| `Connection` (`Network.h`) | one TCP connection: Host (`sf::TcpListener`) or Join (`sf::TcpSocket`), never blocks the window |
| `NetworkPlayer` (`Network.h`) | `: public Opponent`. The person on the other laptop: receives their moves (checked with our legal move generator) and sends ours |
| `Platform.h/.cpp` (helper) | the only file that includes `<windows.h>`: reads the font built into the exe, shows an error box |

The font is **DejaVu Sans** (`assets/`, free licence in `assets/LICENSE-DejaVu.txt`). `gui/chess_gui.rc` builds
it and the app icon into the exe. The pieces and the icon are our own drawings. The GUI files are in their own
folder so that `g++ *.cpp` in the root still builds only the console game.

### Who decides the moves: `Opponent`

Every side of a game is an **`Opponent*`** (abstract class in `Bots.h`). The game loop treats all of them the
same way: when a turn begins it calls `beginTurn()`, and every frame it asks `pollMove()` whether a move is ready.

| Class | `: public Opponent` | How its move arrives |
|---|---|---|
| `LocalPlayer` | `Bots.h` | the person at this computer clicks it (`usesMouse()` is true) |
| `Bot` → `EasyBot`, `MediumBot`, `HardBot` | `Bots.h` | worked out on a second thread (`std::async`) on its own copy of the board |
| `NetworkPlayer` | `gui/Network.h` | a `MOVE` message from the other laptop, checked against our legal moves |

So *Play with Friend* is `LocalPlayer` + `LocalPlayer`, *Play with Computer* is `LocalPlayer` + a `Bot`, and
*Play Online* is `LocalPlayer` + `NetworkPlayer`. `allowsUndo()` is false only for `NetworkPlayer`.

---

## Play online

Two laptops, each running `chess_gui.exe`. Uses SFML's Network module (TCP, port **53000**).

1. **Both laptops on the same network** (the same Wi-Fi, or one cable).
2. Laptop 1: **Play Online** → type your name → **Host Game**. The screen shows this laptop's IP address, for
   example `192.168.1.5`, and *"Waiting for opponent..."* (Cancel goes back). The host plays **White**.
3. Laptop 2: **Play Online** → type your name and the host's IP → **Join Game**. It gives up after 5 seconds
   with a clear message if the host cannot be reached. The joiner plays **Black**.
4. Play. While it is the other player's turn, the panel shows *"Opponent's turn - waiting for ..."* and the board
   is locked. **Resign** and **Draw** work as usual (the other laptop is asked to accept the draw). **Undo**,
   **Save** and **Load** are off in online games.
5. After the game, **Rematch** asks the other player for another game, with the colours swapped.

If one laptop closes the game or loses the connection, the other shows **"Opponent disconnected"** and goes back
to the menu. Every move that arrives is checked with our own legal move generator; an illegal one ends the
connection (*"Connection closed: opponent sent an invalid move"*).

**Windows Firewall:** the first time you click Host Game, Windows asks whether `chess_gui.exe` may use the
network. Tick **Private networks** and click **Allow** (only the host needs this). If you clicked Cancel by
mistake: *Windows Security → Firewall & network protection → Allow an app through firewall* → `chess_gui.exe` →
tick *Private*. Also make sure Windows calls your Wi-Fi a *Private* network (Settings → Network → Wi-Fi →
your network → Private).

**Tips:**
- **University / public Wi-Fi** often stops laptops from seeing each other ("client isolation"), so Join fails.
  Easy fix: turn on the **mobile hotspot** of one phone (or of the host laptop: Settings → Network → Mobile
  hotspot) and connect both laptops to it.
- **Different networks / different cities:** install a free virtual LAN tool such as **Radmin VPN** or
  **Tailscale** on both laptops and join the same network in it. Then use the IP address that tool shows for
  the host (Radmin VPN: `26.x.x.x`, Tailscale: `100.x.x.x`) instead of the Wi-Fi address.
- Trying it on **one laptop**: start `chess_gui.exe` twice, host in one window and join `127.0.0.1` in the other.

The protocol is plain text, one message per line:

| Message | Meaning |
|---|---|
| `HELLO Owais` | first message from both sides: the player's name |
| `MOVE e2 e4` / `MOVE e7 e8 Q` | a move (the letter only for a promotion: Q, R, B or N) |
| `RESIGN` | I give up |
| `DRAW_OFFER`, `DRAW_ACCEPT`, `DRAW_DECLINE` | draw offer and answer |
| `REMATCH`, `REMATCH_ACCEPT`, `REMATCH_DECLINE` | another game after this one, colours swapped |

---

## How to play

The main menu has **New Game**, **Load Game**, **Leaderboard** and **Exit**.
White always moves first. Commands are not case-sensitive:

| Command | What it does |
|---|---|
| `e2 e4` or `e2e4` | move the piece on e2 to e4 |
| `e7 e8 q` | move a pawn to the last rank and promote it straight away (q, r, b or n). Without the letter, the game asks. |
| `e1 g1` | castle (move the King two squares; the Rook jumps over) |
| `moves e2` | highlight every square the piece on e2 can legally move to |
| `undo` | take back the last move (including captures, castling, en passant and promotion) |
| `history` | list all moves of the game |
| `save` | save to a file (press Enter for `savegame.txt`) |
| `draw` | offer a draw; the other player answers y/n |
| `resign` | give up; the other player wins |
| `help` | show the command list |
| `menu` | go back to the main menu |

**Board:** UPPERCASE = White, lowercase = Black. P pawn, N knight, B bishop, R rook, Q queen, K king.
The last move is highlighted in cyan, a King in check is shown in red, and `moves e2` marks targets in green.

Player names must be one word, because `leaderboard.txt` stores each player as `name wins losses draws`
separated by spaces.

---

## Live demo script

Each demo save stops one move before something interesting. Choose **Load Game** and type the file name:

| File | Type this | What happens |
|---|---|---|
| `demo/scholars_mate.txt` | `h5 f7` | Checkmate. The leaderboard is updated. |
| `demo/promotion.txt` | `b7 b8` (or `b7 a8`) | The game asks Q/R/B/N, and the pawn becomes that piece. Then try `undo`. |
| `demo/castling.txt` | `e1 g1`, then `e8 c8` | White castles king-side, Black castles queen-side. Try `moves e1` first. |
| `demo/en_passant.txt` | `e5 d6` | En passant: the pawn on d5 disappears. Then `undo` brings it back. |
| `demo/stalemate.txt` | `c8 e6` | Stalemate (a draw). Black is not in check but has no legal move. |

Good things to show the examiner:
- Bad input: `hello`, `z9 z9`, `e2 e5`, moving the opponent's piece. You get a clear message and no crash.
- A pinned piece cannot move, and you cannot castle through check.

**Graphical version (`chess_gui.exe`)**, about 5 minutes. Maximise the window on the projector first.
1. **Load Game → Scholar's mate** (demo button) → Load. Click the queen on h5, then f7: checkmate, end screen.
   (Show the leaderboard in the console game: `chess.exe` → Leaderboard.)
2. **Main Menu → Load Game → Promotion**. Click b7, then b8: the Q/R/B/N picker opens. Pick the Knight, then
   **Undo** to bring the pawn back.
3. **Load → Castling**. Click the White king: g1 is marked. Click g1: the king and the h1 rook move together.
   Black can then castle queen-side (e8 → c8).
4. **New Game → Play with Computer**. Type `HardBot` as your name to show it is refused (reserved for the
   computer). Then type your own name, choose **Black** and **Hard**: the computer opens the game. Point out
   *"Computer is thinking..."*: the window still reacts (hover the buttons) because the computer runs on a
   second thread.
5. Play a move or two, then **Undo** (takes back both moves) and **Draw** (the computer declines unless it is
   behind). **Save** as `vsbot.txt`, **New Game**, then **Load** `vsbot.txt`: the game continues against HardBot.
6. Resize the window to a strange shape and keep clicking: the board scales and clicks still land on the right
   squares.
7. **Play Online** (two laptops on the phone hotspot, or two windows on one laptop joining `127.0.0.1`): Host on
   one, Join on the other, play a few moves and point out *"Opponent's turn"*. Offer a draw to show the other
   side being asked. Close one window: the other shows *"Opponent disconnected"*.

---

## Files

**`savegame.txt`** (any name can be used when saving):
```
Owais Haris      <- White's name, Black's name
BLACK            <- side to move
rnbqkbnr         <- rank 8 ... rank 1 ('.' = empty, UPPERCASE = White)
pppp.ppp
........
....p...
....P...
........
PPPP.PPP
RNBQKBNR
e2 e4            <- the moves, one per line (a promotion looks like: e7 e8 Q)
e7 e5
```
Loading replays the moves from the starting position. This restores castling rights, en passant and the full
undo history. The game then checks that the result matches the 8 board lines. A missing, broken or edited file
gives a clear error and returns to the menu.

**`leaderboard.txt`**: one line per player, `name wins losses draws`. It is updated after every finished
game and shown sorted by wins.

---

## Tests

`tests/` has its own `main()` and is **not** part of the game. It contains 93 checks:
- **perft** move counts from the start position (depth 1–4: 20 / 400 / 8,902 / 197,281), the "Kiwipete"
  position (depth 1–3: 48 / 2,039 / 97,862) and two more standard positions. These numbers only come out
  right if every rule (castling, en passant, promotion, pins, check) is exactly correct.
- undo of every special move, checkmate and stalemate positions, invalid input, a save → load round trip,
  broken save files, and every demo file.
- the computer opponents: 50 bot-vs-bot games played to the end with only legal moves, HardBot finding
  mate in 1, keeping its queen safe, and choosing a move in under 2 seconds.

`tests/test_network.cpp` is a second test program (66 checks) for online play. It needs SFML, so it is built
separately (`run_network_tests.exe`), and the 93 engine tests above still build without SFML:
- reading and writing every protocol message, and refusing broken ones (`MOVE e2 e9`, `MOVE e7 e8 K`, `CHAT hi`, ...).
- a real host + join on `127.0.0.1` inside the test program (no window): names exchanged, `MOVE e2 e4` /
  `MOVE e7 e5` sent both ways, draw offer/decline/accept, resign, rematch decline/accept.
- an illegal move (`MOVE e8 e1`), a broken line and a move sent out of turn all close the connection, and the
  other side sees the disconnect. Joining when nobody hosts fails with a message, and `update()` never blocks.

Run them from the repo root (the network tests run too if SFML is installed):
```
build_tests.bat          (Windows)
sh build_tests.sh        (Linux / Git Bash)
```

---

## Classes and OOP concepts (for the viva)

Every place an OOP concept is used has a comment starting with `// OOP:`. To list them all:
```
grep -rn "// OOP:" --include=*.h --include=*.cpp .     (Git Bash / Linux)
findstr /s /n /c:"// OOP:" *.h *.cpp                 (Windows cmd)
```

### Source files

Related classes are grouped into one file. Each grouped file starts with a comment that lists the classes in it,
and every class begins at a banner like this:
```
// =============================================================================================
//  Knight
// =============================================================================================
```

| File | Classes inside |
|---|---|
| `Position.h` / `.cpp` | `Position`, `Move` |
| `Pieces.h` / `.cpp` | `Piece` (with `enum class Color`), `Pawn`, `Knight`, `King`, `Rook`, `Bishop`, `Queen` |
| `Board.h` / `.cpp` | `Board` |
| `Player.h` / `.cpp` | `Player` |
| `FileManager.h` / `.cpp` | `FileManager` (and the `SaveData` struct) |
| `Game.h` / `.cpp` | `Game` |
| `Exceptions.h` | `InvalidMoveException`, `InvalidInputException`, `FileException` (header only: each is tiny) |
| `Templates.h` | `History<T>`, `getInput<T>` (with `readLine()` and `askYesNo()`) (header only: templates must be) |
| `Bots.h` / `.cpp` | `Opponent`, `LocalPlayer`, `Bot`, `EasyBot`, `MediumBot`, `HardBot` (who decides the moves) |
| `Console.h` / `.cpp` | `Console` (coloured text) |
| `main.cpp` | `main()` of the console game |
| `gui/Widgets.h` / `.cpp` | `Widget`, `Button`, `TextBox` |
| `gui/Ui.h` / `.cpp` | `Ui`, `PieceArt` |
| `gui/BoardView.h` / `.cpp` | `BoardView` |
| `gui/GuiGame.h` / `.cpp` | `GuiGame` |
| `gui/Network.h` / `.cpp` | `NetMessage`, `Protocol`, `Connection`, `NetworkPlayer` (online play) |
| `gui/Platform.h` / `.cpp` | helper functions, the only code that includes `<windows.h>` |
| `gui/IconData.h`, `gui/main_gui.cpp` | the window icon bytes; `main()` of the graphical version |
| `tests/` | the automated tests (their own `main()`; `test_network.cpp` is a separate program) |

### Classes

| Class | Job |
|---|---|
| `Position` | a square (row, col); parses `"e2"`; `==` / `!=` |
| `Piece` (abstract) | colour, position, `hasMoved`; pure virtual `isValidMove()`; virtual `display()`; virtual destructor; `static pieceCount` |
| `Pawn`, `Knight`, `King` | `: public Piece` (single inheritance) |
| `Rook`, `Bishop` | `: virtual public Piece` (virtual inheritance) |
| `Queen` | `: public Rook, public Bishop` (multiple inheritance). Calls `Piece(...)` itself and overrides `display()` etc. to resolve the ambiguity |
| `Board` | owns all 32 pieces (composition); move/undo; check detection; `movePiece` is overloaded; `friend operator<<`; `friend class Game` |
| `Move` | everything needed to undo a move exactly |
| `History<T>` | template stack (`History<Move>` in Game) |
| `Player` | name, captured pieces, wins/losses/draws; `++player` adds a win |
| `Game` | menu, turns, commands, checkmate/stalemate; `static totalGames` |
| `FileManager` | save/load game, leaderboard (`std::map`, `std::sort`) |
| `InvalidMoveException`, `InvalidInputException`, `FileException` | `: public std::exception`, caught in Game so play continues |
| `Console` (extra) | colours: `SetConsoleTextAttribute` on Windows, ANSI codes elsewhere |
| `Opponent` (abstract, extra) | who decides one side's moves: pure virtual `beginTurn()`, `pollMove()`, `describe()`; virtual destructor |
| `LocalPlayer` (extra) | `: public Opponent`. The person at this computer (moves come from the mouse) |
| `Bot` (abstract, extra) | `: public Opponent`. Computer opponent: pure virtual `chooseMove(const Board&, Color)`, run on a second thread; uses Board's own legal move generator |
| `EasyBot`, `MediumBot`, `HardBot` (extra) | `: public Bot`. Easy: random legal move. Medium: 1-move look-ahead (captures, checks, no hanging pieces). Hard: minimax + alpha-beta, depth 4 within 1.5 s, material + piece-square evaluation |
| `NetworkPlayer` (extra, `gui/Network.h`) | `: public Opponent`. The player on the other laptop; every received move is checked with `Board::generateLegalMoves()` |
| `Protocol`, `Connection` (extra, `gui/Network.h`) | online messages (static members) and one TCP connection (`sf::TcpListener`, `sf::TcpSocket`, non-blocking) |
| `getInput<T>` (extra, in `Templates.h`) | `template <class T> T getInput(prompt)`: safe input that never leaves `cin` broken |

Where to find each concept:

| Concept | Where |
|---|---|
| Constructors / destructors | `Board::Board()` places 32 pieces; `Board::~Board()` deletes all pieces, including captured ones |
| Function overloading | `Board::movePiece(Position, Position)` and `Board::movePiece(const std::string&)` |
| Function overriding | `isValidMove()` and `display()` in every piece class (`Pieces.cpp`) |
| Runtime polymorphism | `Board::isLegalMove()` and `Board::isSquareAttacked()` call `piece->isValidMove()` / `canAttack()` through `Piece*` |
| Static members | `Piece::pieceCount`, `Game::totalGames` |
| Friends | `operator<<` is a friend of Board; `Game` is a friend class of Board (it reads `grid` to draw it) |
| Operator overloading | `Position ==, !=`, `<<` for Board and Piece, `Player ++` |
| Exceptions | thrown in `Position`, `Board::movePiece`, `FileManager`; caught in `Game::playLoop()` and `Game::run()` |
| File handling | `FileManager.cpp` (`ofstream` / `ifstream`) |
| Templates | `Templates.h`: `History<T>` (class template) and `getInput<T>` (function template) |
| STL | `std::vector<Move>`, `std::vector<Piece*>`, `std::map<std::string, Player>`, `std::sort`, `std::find_if` (finding the King) |
