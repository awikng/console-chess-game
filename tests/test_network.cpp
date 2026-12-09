// Tests for online play (tests only, not part of the game). This file has its own main() and is built
// separately from the engine tests, because it needs SFML's Network module (see build_tests.bat).
// Host and join both run inside this one program, on 127.0.0.1 (no window, no firewall prompt).
//
// Build (Windows, MSYS2 UCRT64):
//   g++ -std=c++17 -Wall -Wextra -O2 -static -DSFML_STATIC -I. -IC:\msys64\ucrt64\include -o run_network_tests.exe
//       tests\test_network.cpp gui\Network.cpp Board.cpp Bots.cpp Pieces.cpp Position.cpp
//       -LC:\msys64\ucrt64\lib -lsfml-network-s -lsfml-system-s -lws2_32 -lwinmm

#include "../Board.h"
#include "../gui/Network.h"

#include <iostream>
#include <string>

static int passed = 0;
static int failed = 0;

static void check(bool condition, const std::string& name) {
    if (condition) {
        passed++;
        std::cout << "  [PASS] " << name << "\n";
    } else {
        failed++;
        std::cout << "  [FAIL] " << name << "\n";
    }
}

// The tests use their own port, so they never clash with a game that is hosting on 53000
static const unsigned short TEST_PORT = 53001;

// ---------------------------------------------------------------------------------------------
// Protocol: reading and writing message lines
// ---------------------------------------------------------------------------------------------

static bool parses(const std::string& line) {
    NetMessage message;
    return Protocol::parse(line, message);
}

static void testProtocol() {
    std::cout << "\nProtocol messages\n";
    NetMessage m;

    check(Protocol::parse("HELLO Owais", m) && m.type == MessageType::HELLO && m.name == "Owais",
          "HELLO Owais -> name Owais");
    check(Protocol::parse("MOVE e2 e4", m) && m.type == MessageType::MOVE && m.from == Position(1, 4) &&
              m.to == Position(3, 4) && m.promotion == ' ',
          "MOVE e2 e4 -> e2 to e4, no promotion");
    check(Protocol::parse("MOVE e7 e8 Q", m) && m.from == Position("e7") && m.to == Position("e8") &&
              m.promotion == 'Q',
          "MOVE e7 e8 Q -> promotion Q");
    check(Protocol::parse("MOVE a2 a1 N", m) && m.promotion == 'N', "MOVE a2 a1 N -> promotion N");
    check(Protocol::parse("RESIGN", m) && m.type == MessageType::RESIGN, "RESIGN");
    check(Protocol::parse("DRAW_OFFER", m) && m.type == MessageType::DRAW_OFFER, "DRAW_OFFER");
    check(Protocol::parse("DRAW_ACCEPT", m) && m.type == MessageType::DRAW_ACCEPT, "DRAW_ACCEPT");
    check(Protocol::parse("DRAW_DECLINE", m) && m.type == MessageType::DRAW_DECLINE, "DRAW_DECLINE");
    check(Protocol::parse("REMATCH", m) && m.type == MessageType::REMATCH, "REMATCH");
    check(Protocol::parse("REMATCH_ACCEPT", m) && m.type == MessageType::REMATCH_ACCEPT, "REMATCH_ACCEPT");
    check(Protocol::parse("REMATCH_DECLINE", m) && m.type == MessageType::REMATCH_DECLINE, "REMATCH_DECLINE");
    check(Protocol::parse("  MOVE   g1  f3  ", m) && m.from == Position("g1") && m.to == Position("f3"),
          "extra spaces are allowed");

    // Everything below must be refused
    const char* bad[] = {
        "",               // empty line
        "HELLO",          // no name
        "HELLO two words",// name with a space
        "MOVE",           // no squares
        "MOVE e2",        // one square
        "MOVE e2 e9",     // not a square
        "MOVE z1 e4",     // not a square
        "MOVE e7 e8 K",   // cannot promote to a king
        "MOVE e7 e8 q",   // letters are upper case
        "MOVE e2 e4 Q X", // too many words
        "move e2 e4",     // keywords are upper case
        "RESIGN now",     // extra word
        "CHAT hello",     // not part of our protocol
        "GET / HTTP/1.1"  // some other program
    };
    for (const char* line : bad) {
        check(!parses(line), std::string("refused: \"") + line + "\"");
    }

    // Writing, then reading back
    check(Protocol::hello("Haris") == "HELLO Haris", "hello() writes HELLO Haris");
    check(Protocol::move(Position("e2"), Position("e4"), ' ') == "MOVE e2 e4", "move() writes MOVE e2 e4");
    check(Protocol::move(Position("b7"), Position("b8"), 'R') == "MOVE b7 b8 R", "move() writes the promotion");
    check(Protocol::word(MessageType::DRAW_OFFER) == "DRAW_OFFER", "word() writes DRAW_OFFER");
    check(Protocol::parse(Protocol::move(Position("h7"), Position("h8"), 'B'), m) && m.from == Position("h7") &&
              m.to == Position("h8") && m.promotion == 'B',
          "round trip: move() then parse()");
}

// ---------------------------------------------------------------------------------------------
// A real connection on this computer
// ---------------------------------------------------------------------------------------------

// Updates both sides for a while (every 5 ms), like the game does every frame
static void pump(NetworkPlayer& a, NetworkPlayer& b, int milliseconds) {
    sf::Clock clock;
    while (clock.getElapsedTime() < sf::milliseconds(milliseconds)) {
        a.update();
        b.update();
        sf::sleep(sf::milliseconds(5));
    }
}

// Updates both connections until both are READY (or something failed, or 3 seconds passed)
static bool connectBoth(Connection& host, Connection& join) {
    sf::Clock clock;
    while (clock.getElapsedTime() < sf::seconds(3)) {
        host.update();
        join.update();
        if (host.getState() == ConnectionState::READY && join.getState() == ConnectionState::READY) {
            return true;
        }
        if (host.getState() == ConnectionState::FAILED || join.getState() == ConnectionState::FAILED) {
            return false;
        }
        sf::sleep(sf::milliseconds(5));
    }
    return false;
}

// Plays a move on 'board' and tells both NetworkPlayers about it (the GUI does the same)
static void playOn(Board& board, const std::string& from, const std::string& to, NetworkPlayer& player,
                   Color by) {
    Move move = board.applyMove(Position(from), Position(to), ' ');
    player.movePlayed(move, by);
}

static void testHostAndJoin() {
    std::cout << "\nHost and join on 127.0.0.1\n";

    Connection host;
    Connection join;
    check(host.host("Owais", TEST_PORT, sf::IpAddress::LocalHost), "host starts listening");
    check(host.getState() == ConnectionState::WAITING, "host is WAITING");

    Connection second;  // (SFML prints "Failed to bind listener socket" here: that is expected)
    check(!second.host("Other", TEST_PORT, sf::IpAddress::LocalHost), "a second host on the same port fails");
    check(second.getState() == ConnectionState::FAILED && !second.getError().empty(), "...with an error message");

    join.join("Haris", "127.0.0.1", TEST_PORT, sf::seconds(2));
    check(join.getState() == ConnectionState::CONNECTING, "join is CONNECTING");
    check(connectBoth(host, join), "both sides become READY");
    check(host.getOtherName() == "Haris", "host learns the name Haris");
    check(join.getOtherName() == "Owais", "joiner learns the name Owais");

    // The host plays White, so on the host the NetworkPlayer is Black (and the other way round)
    NetworkPlayer blackOnHost(&host, Color::BLACK);
    NetworkPlayer whiteOnJoin(&join, Color::WHITE);
    blackOnHost.startGame();
    whiteOnJoin.startGame();
    Board hostBoard;
    Board joinBoard;

    // 1. e4 (played on the host, arrives on the joiner)
    whiteOnJoin.beginTurn(joinBoard, Color::WHITE);
    playOn(hostBoard, "e2", "e4", blackOnHost, Color::WHITE);
    pump(blackOnHost, whiteOnJoin, 200);
    Move received;
    bool gotMove = whiteOnJoin.pollMove(received);
    check(gotMove && received.getFrom() == Position("e2") && received.getTo() == Position("e4"),
          "joiner receives MOVE e2 e4");
    if (gotMove) {
        joinBoard.applyMove(received.getFrom(), received.getTo(), received.getPromotion());
    }

    // 1... e5 (played on the joiner, arrives on the host)
    blackOnHost.beginTurn(hostBoard, Color::BLACK);
    playOn(joinBoard, "e7", "e5", whiteOnJoin, Color::BLACK);
    pump(blackOnHost, whiteOnJoin, 200);
    gotMove = blackOnHost.pollMove(received);
    check(gotMove && received.getFrom() == Position("e7") && received.getTo() == Position("e5"),
          "host receives MOVE e7 e5");
    if (gotMove) {
        hostBoard.applyMove(received.getFrom(), received.getTo(), received.getPromotion());
    }
    check(!blackOnHost.pollMove(received), "no more moves waiting");

    // Draw offer and answer
    blackOnHost.offerDraw();
    pump(blackOnHost, whiteOnJoin, 200);
    check(whiteOnJoin.pollEvent() == NetEvent::DRAW_OFFERED, "joiner sees DRAW_OFFER");
    whiteOnJoin.answerDraw(false);
    pump(blackOnHost, whiteOnJoin, 200);
    check(blackOnHost.pollEvent() == NetEvent::DRAW_DECLINED, "host sees DRAW_DECLINE");
    whiteOnJoin.offerDraw();
    pump(blackOnHost, whiteOnJoin, 200);
    check(blackOnHost.pollEvent() == NetEvent::DRAW_OFFERED, "host sees DRAW_OFFER");
    blackOnHost.answerDraw(true);
    pump(blackOnHost, whiteOnJoin, 200);
    check(whiteOnJoin.pollEvent() == NetEvent::DRAW_ACCEPTED, "joiner sees DRAW_ACCEPT");

    // Resign
    whiteOnJoin.sendResign();
    pump(blackOnHost, whiteOnJoin, 200);
    check(blackOnHost.pollEvent() == NetEvent::RESIGNED, "host sees RESIGN");
    check(blackOnHost.pollEvent() == NetEvent::NONE, "no other events");

    // Rematch handshake after the game
    blackOnHost.endGame();
    whiteOnJoin.endGame();
    blackOnHost.offerRematch();
    pump(blackOnHost, whiteOnJoin, 200);
    check(whiteOnJoin.pollEvent() == NetEvent::REMATCH_OFFERED, "joiner sees REMATCH");
    whiteOnJoin.answerRematch(false);
    pump(blackOnHost, whiteOnJoin, 200);
    check(blackOnHost.pollEvent() == NetEvent::REMATCH_DECLINED, "host sees REMATCH_DECLINE");
    whiteOnJoin.offerRematch();
    pump(blackOnHost, whiteOnJoin, 200);
    check(blackOnHost.pollEvent() == NetEvent::REMATCH_OFFERED, "host sees REMATCH");
    blackOnHost.answerRematch(true);
    pump(blackOnHost, whiteOnJoin, 200);
    check(whiteOnJoin.pollEvent() == NetEvent::REMATCH_ACCEPTED, "joiner sees REMATCH_ACCEPT");

    // An illegal move is refused and ends the connection. White to move (after 1. e4 e5):
    // the host sends a move that is not legal.
    blackOnHost.startGame();
    whiteOnJoin.startGame();
    whiteOnJoin.beginTurn(joinBoard, Color::WHITE);
    host.send("MOVE e8 e1");
    pump(blackOnHost, whiteOnJoin, 200);
    check(!whiteOnJoin.pollMove(received), "illegal MOVE e8 e1 is not played");
    check(whiteOnJoin.pollEvent() == NetEvent::INVALID_MOVE, "joiner reports INVALID_MOVE");
    check(join.getState() == ConnectionState::CLOSED, "joiner closed the connection");
    pump(blackOnHost, whiteOnJoin, 300);
    check(blackOnHost.pollEvent() == NetEvent::DISCONNECTED, "host sees the disconnect");
    check(host.getError() == "Opponent disconnected", "host's error: Opponent disconnected");
}

static void testBrokenMessages() {
    std::cout << "\nBroken messages close the connection\n";
    Connection host;
    Connection join;
    host.host("Owais", TEST_PORT, sf::IpAddress::LocalHost);
    join.join("Haris", "127.0.0.1", TEST_PORT, sf::seconds(2));
    check(connectBoth(host, join), "connected again on the same port");

    NetworkPlayer blackOnHost(&host, Color::BLACK);
    NetworkPlayer whiteOnJoin(&join, Color::WHITE);
    blackOnHost.startGame();
    whiteOnJoin.startGame();
    host.send("NONSENSE 123");
    pump(blackOnHost, whiteOnJoin, 200);
    check(whiteOnJoin.pollEvent() == NetEvent::INVALID_MOVE, "a broken line is refused");
    check(blackOnHost.pollEvent() == NetEvent::DISCONNECTED, "the sender sees the disconnect");
}

static void testOutOfTurnMove() {
    std::cout << "\nA move sent on our turn is refused\n";
    Connection host;
    Connection join;
    host.host("Owais", TEST_PORT, sf::IpAddress::LocalHost);
    join.join("Haris", "127.0.0.1", TEST_PORT, sf::seconds(2));
    check(connectBoth(host, join), "connected");

    NetworkPlayer blackOnHost(&host, Color::BLACK);
    blackOnHost.startGame();
    Board board;
    join.send("MOVE e7 e5");  // Black moves first: not allowed, it is White's turn
    sf::Clock clock;
    while (clock.getElapsedTime() < sf::milliseconds(200)) {
        blackOnHost.update();
        join.update();
        sf::sleep(sf::milliseconds(5));
    }
    playOn(board, "e2", "e4", blackOnHost, Color::WHITE);  // our move: finds their move waiting
    check(blackOnHost.pollEvent() == NetEvent::INVALID_MOVE, "out-of-turn move -> INVALID_MOVE");
}

static void testJoinFailures() {
    std::cout << "\nJoining when nobody is hosting\n";
    Connection join;
    join.join("Haris", "127.0.0.1", TEST_PORT + 1, sf::seconds(1));

    sf::Clock clock;
    sf::Time slowestUpdate = sf::Time::Zero;
    while (join.getState() == ConnectionState::CONNECTING && clock.getElapsedTime() < sf::seconds(5)) {
        sf::Clock one;
        join.update();
        if (one.getElapsedTime() > slowestUpdate) {
            slowestUpdate = one.getElapsedTime();
        }
        sf::sleep(sf::milliseconds(5));
    }
    check(join.getState() == ConnectionState::FAILED, "join FAILED (nobody is listening)");
    check(join.getError().find("Could not connect") != std::string::npos, "error: " + join.getError());
    check(slowestUpdate < sf::milliseconds(50), "update() never blocked the caller");

    Connection cancelled;
    cancelled.join("Haris", "127.0.0.1", TEST_PORT + 1, sf::seconds(1));
    cancelled.close();
    check(cancelled.getState() == ConnectionState::CLOSED, "close() while connecting -> CLOSED");
    // (its destructor waits for the connect thread to finish)
}

int main() {
    std::cout << "Royal Chess - online play tests\n";
    testProtocol();
    testHostAndJoin();
    testBrokenMessages();
    testOutOfTurnMove();
    testJoinFailures();

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
