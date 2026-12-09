#ifndef GUI_NETWORK_H
#define GUI_NETWORK_H

// Network.h - playing against a person on another computer, with SFML's Network module
// (sf::TcpListener waits for a player, sf::TcpSocket carries the messages).
// Classes in this file (each one starts at a banner below):
//   NetMessage, Protocol   the messages the two computers send each other, as one line of text each
//   Connection             one TCP connection: Host (wait for a player) or Join (connect to a host),
//                          then both sides say HELLO. It never blocks, so the window never freezes.
//   NetworkPlayer          : public Opponent   (the player on the other computer)
//
// The protocol (every message is one line of text ending with '\n'):
//   HELLO <name>                                first message from both sides (name = one word)
//   MOVE e2 e4  /  MOVE e7 e8 Q                 a move; the letter only for a promotion (Q, R, B or N)
//   RESIGN
//   DRAW_OFFER, DRAW_ACCEPT, DRAW_DECLINE
//   REMATCH, REMATCH_ACCEPT, REMATCH_DECLINE    after a game; in the new game the colours swap

#include <future>
#include <string>
#include <vector>

#include <SFML/Network.hpp>

#include "../Board.h"
#include "../Bots.h"
#include "../Position.h"

// =============================================================================================
//  NetMessage and Protocol
// =============================================================================================

enum class MessageType {
    HELLO, MOVE, RESIGN, DRAW_OFFER, DRAW_ACCEPT, DRAW_DECLINE, REMATCH, REMATCH_ACCEPT, REMATCH_DECLINE
};

// One message, after it has been read from a line of text
struct NetMessage {
    MessageType type = MessageType::HELLO;
    std::string name;      // HELLO only
    Position from;         // MOVE only
    Position to;           // MOVE only
    char promotion = ' ';  // MOVE only: 'Q', 'R', 'B', 'N', or ' ' when it is not a promotion
};

// Turns messages into lines of text and back.
// OOP: static members — the protocol needs no object, so it is used as Protocol::parse(...)
class Protocol {
public:
    static const unsigned short PORT = 53000;  // the TCP port the host listens on

    // Reads one line. Returns false (and leaves 'message' alone) if the line is not a valid message.
    static bool parse(const std::string& line, NetMessage& message);

    static std::string hello(const std::string& name);                     // "HELLO Owais"
    static std::string move(Position from, Position to, char promotion);  // "MOVE e2 e4", "MOVE e7 e8 Q"
    static std::string word(MessageType type);                             // "RESIGN", "DRAW_OFFER", ...
};

// =============================================================================================
//  Connection
// =============================================================================================

enum class ConnectionState {
    CLOSED,      // not connected (never started, or closed by us)
    WAITING,     // host: listening for a player
    CONNECTING,  // join: trying to reach the host
    GREETING,    // connected; waiting for the other side's HELLO
    READY,       // both names known: messages can flow
    FAILED       // could not connect, or the connection broke (see getError())
};

// One connection to the other computer.
// Everything is non-blocking: call update() every frame and it does whatever is possible right now.
// Only joining has to wait (for the host to answer), so that part runs on a second thread (std::async).
class Connection {
private:
    sf::TcpListener listener;               // host only: waits for the other computer
    sf::TcpSocket socket;                   // the connection itself
    std::future<std::string> connecting;    // join only: "" = connected, otherwise the error message
    ConnectionState state;
    std::string myName;
    std::string otherName;
    std::string error;
    std::string received;                   // bytes that are not a complete line yet
    std::string toSend;                     // bytes the socket could not take yet
    std::vector<std::string> lines;         // complete lines received (after the HELLO), oldest first
    sf::Clock greetingClock;                // the other side has 10 seconds to say HELLO

    void startGreeting();
    void sendWaiting();
    void receiveWaiting();
    void fail(const std::string& message);

public:
    Connection();
    // OOP: destructor — waits for a connect thread that is still running, then closes the socket
    ~Connection();

    // Owns a socket and maybe a running thread, so it cannot be copied
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    // Host: start waiting for a player. Returns false (see getError()) if the port is already in use.
    // 'address' = which network to listen on: Any (all of them), or LocalHost (this computer only, for tests).
    bool host(const std::string& name, unsigned short port = Protocol::PORT,
              const sf::IpAddress& address = sf::IpAddress::Any);

    // Join: start connecting to a host. Gives up after 'timeout'.
    void join(const std::string& name, const std::string& hostAddress, unsigned short port = Protocol::PORT,
              sf::Time timeout = sf::seconds(5));

    void update();                          // call every frame
    void send(const std::string& line);     // queue one message (the '\n' is added here)
    bool nextLine(std::string& line);       // the oldest received line, if there is one
    void close();                           // stop: no more messages either way

    // True while a connect thread is still running: deleting the Connection now would wait for it
    bool isBusy() const;

    ConnectionState getState() const;
    std::string getError() const;
    std::string getOtherName() const;

    // This computer's address in the local network (what the other player types to join)
    static std::string localAddress();
};

// =============================================================================================
//  NetworkPlayer
// =============================================================================================

// Things that can happen in an online game besides moves
enum class NetEvent {
    NONE, RESIGNED, DRAW_OFFERED, DRAW_ACCEPTED, DRAW_DECLINED,
    REMATCH_OFFERED, REMATCH_ACCEPTED, REMATCH_DECLINED,
    INVALID_MOVE,  // the other side sent a move that is not legal (or a broken message): the connection is closed
    DISCONNECTED   // the connection broke
};

// The person on the other computer. Their moves arrive as MOVE messages, and every one is checked with our
// own legal move generator before it is played. Our moves are sent to them in movePlayed().
// OOP: single inheritance — a NetworkPlayer is an Opponent (just like LocalPlayer and Bot)
class NetworkPlayer : public Opponent {
private:
    Connection* connection;             // not owned: GuiGame owns the Connection
    Color side;                         // the colour the OTHER computer plays
    bool gameRunning;                   // moves are only accepted while a game is being played
    bool theirTurn;                     // has beginTurn() been called for their current turn?
    Board* checkBoard;                  // a copy of the position, to work out the legal moves (made with new)
    std::vector<Move> legalMoves;       // their legal moves this turn
    std::vector<NetMessage> movesIn;    // MOVE messages that have arrived but were not played yet
    std::vector<NetEvent> events;       // other things that happened, oldest first
    bool closedByUs;                    // we closed the connection (invalid move): not a "disconnect"
    bool disconnectReported;

    bool handleLine(const std::string& line);  // false = stop reading for now (a new game may start)
    void reject();                      // the other side broke the rules: close the connection

public:
    NetworkPlayer(Connection* connection, Color side);
    ~NetworkPlayer();

    NetworkPlayer(const NetworkPlayer&) = delete;
    NetworkPlayer& operator=(const NetworkPlayer&) = delete;

    // OOP: function overriding — the network player's version of each Opponent function
    void beginTurn(const Board& board, Color side) override;
    bool pollMove(Move& move) override;
    void movePlayed(const Move& move, Color by) override;  // sends OUR moves to the other computer
    void cancelTurn() override;
    bool allowsUndo() const override;                      // false: you cannot take back a move online
    std::string describe() const override;

    void update();         // read the messages that arrived (call every frame)
    NetEvent pollEvent();  // the oldest event, or NetEvent::NONE

    void startGame();      // a new game begins: accept moves
    void endGame();        // the game is over: ignore moves that still arrive

    void sendResign();
    void offerDraw();
    void answerDraw(bool accept);
    void offerRematch();
    void answerRematch(bool accept);

    Color getSide() const;
};

#endif
