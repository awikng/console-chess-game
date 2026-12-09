// Network.cpp - the code of the classes declared in Network.h (online play):
//   Protocol, Connection, NetworkPlayer

#include "Network.h"

#include "../Exceptions.h"

#include <cctype>
#include <sstream>

// =============================================================================================
//  NetMessage and Protocol
// =============================================================================================

// The messages that are only one word, with their text
static const MessageType ONE_WORD_TYPES[7] = {
    MessageType::RESIGN, MessageType::DRAW_OFFER, MessageType::DRAW_ACCEPT, MessageType::DRAW_DECLINE,
    MessageType::REMATCH, MessageType::REMATCH_ACCEPT, MessageType::REMATCH_DECLINE};
static const char* const ONE_WORD_TEXT[7] = {"RESIGN", "DRAW_OFFER", "DRAW_ACCEPT", "DRAW_DECLINE",
                                             "REMATCH", "REMATCH_ACCEPT", "REMATCH_DECLINE"};

// A player name in HELLO: one word of visible characters, at most 20 of them
static bool isValidName(const std::string& name) {
    if (name.empty() || name.size() > 20) {
        return false;
    }
    for (size_t i = 0; i < name.size(); i++) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (c <= 32 || c >= 127) {
            return false;
        }
    }
    return true;
}

bool Protocol::parse(const std::string& line, NetMessage& message) {
    // Split the line into words
    std::istringstream in(line);
    std::vector<std::string> words;
    std::string word;
    while (in >> word) {
        words.push_back(word);
    }
    if (words.empty()) {
        return false;
    }

    NetMessage result;
    if (words[0] == "HELLO") {
        if (words.size() != 2 || !isValidName(words[1])) {
            return false;
        }
        result.type = MessageType::HELLO;
        result.name = words[1];
        message = result;
        return true;
    }

    if (words[0] == "MOVE") {
        if (words.size() != 3 && words.size() != 4) {
            return false;
        }
        // OOP: exception handling — Position("z9") throws InvalidInputException: then it is not a valid move
        try {
            result.from = Position(words[1]);
            result.to = Position(words[2]);
        } catch (const InvalidInputException&) {
            return false;
        }
        if (words.size() == 4) {
            const std::string& letter = words[3];
            if (letter != "Q" && letter != "R" && letter != "B" && letter != "N") {
                return false;
            }
            result.promotion = letter[0];
        }
        result.type = MessageType::MOVE;
        message = result;
        return true;
    }

    for (int i = 0; i < 7; i++) {
        if (words[0] == ONE_WORD_TEXT[i]) {
            if (words.size() != 1) {
                return false;
            }
            result.type = ONE_WORD_TYPES[i];
            message = result;
            return true;
        }
    }
    return false;  // an unknown word
}

std::string Protocol::hello(const std::string& name) {
    return "HELLO " + name;
}

std::string Protocol::move(Position from, Position to, char promotion) {
    std::string text = "MOVE " + from.toString() + " " + to.toString();
    if (promotion != ' ') {
        text += " ";
        text += promotion;
    }
    return text;
}

std::string Protocol::word(MessageType type) {
    for (int i = 0; i < 7; i++) {
        if (ONE_WORD_TYPES[i] == type) {
            return ONE_WORD_TEXT[i];
        }
    }
    return "";  // HELLO and MOVE need data: use hello() and move()
}

// =============================================================================================
//  Connection
// =============================================================================================

// Runs on the second thread: connecting may take seconds (or until the timeout), and so may turning
// a name into an address. The window keeps running meanwhile. Returns "" or an error message.
static std::string connectInBackground(sf::TcpSocket* socket, std::string hostText, unsigned short port,
                                       sf::Time timeout) {
    sf::IpAddress address(hostText);
    if (address == sf::IpAddress::None) {
        return "\"" + hostText + "\" is not a valid IP address.";
    }
    if (socket->connect(address, port, timeout) != sf::Socket::Done) {
        return "Could not connect to " + hostText + ". Is the host waiting for you?";
    }
    return "";
}

Connection::Connection() : state(ConnectionState::CLOSED) {}

Connection::~Connection() {
    if (connecting.valid()) {
        connecting.wait();  // the thread uses 'socket', so it must finish first
    }
}

bool Connection::host(const std::string& name, unsigned short port, const sf::IpAddress& address) {
    close();
    myName = name;
    error = "";
    listener.setBlocking(false);  // accept() must never wait
    if (listener.listen(port, address) != sf::Socket::Done) {
        fail("Port " + std::to_string(port) + " is already in use. Is another game already hosting?");
        return false;
    }
    state = ConnectionState::WAITING;
    return true;
}

void Connection::join(const std::string& name, const std::string& hostAddress, unsigned short port,
                      sf::Time timeout) {
    close();
    myName = name;
    error = "";
    socket.setBlocking(true);  // the second thread may wait; the window does not
    state = ConnectionState::CONNECTING;
    connecting = std::async(std::launch::async, connectInBackground, &socket, hostAddress, port, timeout);
}

void Connection::update() {
    if (state == ConnectionState::WAITING) {
        // Has a player arrived? (non-blocking: NotReady simply means "not yet")
        sf::Socket::Status status = listener.accept(socket);
        if (status == sf::Socket::Done) {
            listener.close();  // only one opponent
            socket.setBlocking(false);
            startGreeting();
        } else if (status != sf::Socket::NotReady) {
            fail("Could not accept the other player.");
        }
    } else if (state == ConnectionState::CONNECTING) {
        if (connecting.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return;  // still trying
        }
        std::string result = connecting.get();
        if (result.empty()) {
            socket.setBlocking(false);
            startGreeting();
        } else {
            fail(result);
        }
    }

    if (state == ConnectionState::GREETING || state == ConnectionState::READY) {
        sendWaiting();
        receiveWaiting();
    }

    if (state == ConnectionState::GREETING) {
        // The very first line must be the other side's HELLO
        if (!lines.empty()) {
            NetMessage message;
            if (Protocol::parse(lines[0], message) && message.type == MessageType::HELLO) {
                otherName = message.name;
                lines.erase(lines.begin());
                state = ConnectionState::READY;
            } else {
                fail("The other program does not speak our chess protocol.");
            }
        } else if (greetingClock.getElapsedTime() > sf::seconds(10)) {
            fail("The other player did not answer.");
        }
    }
}

void Connection::startGreeting() {
    state = ConnectionState::GREETING;
    greetingClock.restart();
    send(Protocol::hello(myName));
}

void Connection::send(const std::string& line) {
    if (state != ConnectionState::GREETING && state != ConnectionState::READY) {
        return;
    }
    toSend += line + "\n";
    sendWaiting();
}

// Give the socket as much of 'toSend' as it takes right now (it may take only part of it)
void Connection::sendWaiting() {
    if (toSend.empty()) {
        return;
    }
    std::size_t sent = 0;
    sf::Socket::Status status = socket.send(toSend.data(), toSend.size(), sent);
    toSend.erase(0, sent);
    if (status == sf::Socket::Disconnected || status == sf::Socket::Error) {
        fail("Opponent disconnected");
    }
}

// Read everything that has arrived and cut it into lines
void Connection::receiveWaiting() {
    char buffer[1024];
    while (true) {
        std::size_t count = 0;
        sf::Socket::Status status = socket.receive(buffer, sizeof(buffer), count);
        if (status == sf::Socket::Done) {
            received.append(buffer, count);
            continue;
        }
        if (status != sf::Socket::NotReady) {
            fail("Opponent disconnected");  // lines already received stay readable
        }
        break;
    }

    size_t end = received.find('\n');
    while (end != std::string::npos) {
        std::string line = received.substr(0, end);
        received.erase(0, end + 1);
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
        end = received.find('\n');
    }
    if (received.size() > 1000) {
        fail("The other program sent something that is not a chess message.");
    }
}

bool Connection::nextLine(std::string& line) {
    if (lines.empty()) {
        return false;
    }
    line = lines[0];
    lines.erase(lines.begin());
    return true;
}

void Connection::fail(const std::string& message) {
    if (state == ConnectionState::FAILED) {
        return;  // keep the first reason
    }
    error = message;
    state = ConnectionState::FAILED;
    listener.close();
    if (!isBusy()) {
        socket.disconnect();
    }
}

void Connection::close() {
    state = ConnectionState::CLOSED;
    listener.close();
    if (!isBusy()) {
        socket.disconnect();  // (a connect thread still running owns the socket until it finishes)
    }
    received.clear();
    toSend.clear();
    lines.clear();
}

bool Connection::isBusy() const {
    return connecting.valid() && connecting.wait_for(std::chrono::seconds(0)) != std::future_status::ready;
}

ConnectionState Connection::getState() const {
    return state;
}

std::string Connection::getError() const {
    return error;
}

std::string Connection::getOtherName() const {
    return otherName;
}

std::string Connection::localAddress() {
    sf::IpAddress address = sf::IpAddress::getLocalAddress();
    if (address == sf::IpAddress::None || address == sf::IpAddress::Any) {
        return "unknown (is this computer on a network?)";
    }
    return address.toString();
}

// =============================================================================================
//  NetworkPlayer
// =============================================================================================

NetworkPlayer::NetworkPlayer(Connection* connection, Color side)
    : connection(connection), side(side), gameRunning(false), theirTurn(false), checkBoard(nullptr),
      closedByUs(false), disconnectReported(false) {}

NetworkPlayer::~NetworkPlayer() {
    delete checkBoard;
}

// Work out their legal moves now, on our own copy of the position
void NetworkPlayer::beginTurn(const Board& board, Color sideToMove) {
    if (checkBoard == nullptr) {
        checkBoard = new Board();
    }
    checkBoard->copyPositionFrom(board);
    legalMoves = checkBoard->generateLegalMoves(sideToMove);  // our perft-tested move generator
    theirTurn = true;
}

// Hands over their next move, but only if it is one of their legal moves
bool NetworkPlayer::pollMove(Move& move) {
    if (!theirTurn || movesIn.empty()) {
        return false;
    }
    NetMessage message = movesIn[0];
    movesIn.erase(movesIn.begin());

    for (size_t i = 0; i < legalMoves.size(); i++) {
        const Move& legal = legalMoves[i];
        if (legal.getFrom() == message.from && legal.getTo() == message.to &&
            legal.getPromotion() == message.promotion) {
            move = Move(message.from, message.to, message.promotion);
            theirTurn = false;
            return true;
        }
    }
    reject();  // not a legal move in this position
    return false;
}

void NetworkPlayer::movePlayed(const Move& move, Color by) {
    if (by == side || !gameRunning) {
        return;  // their own move (they know it already)
    }
    if (!movesIn.empty()) {
        reject();  // they sent a move while it was OUR turn
        return;
    }
    char promotion = move.isPromotion() ? move.getPromotion() : ' ';
    connection->send(Protocol::move(move.getFrom(), move.getTo(), promotion));
}

void NetworkPlayer::cancelTurn() {
    theirTurn = false;
}

bool NetworkPlayer::allowsUndo() const {
    return false;
}

std::string NetworkPlayer::describe() const {
    return "online";
}

void NetworkPlayer::update() {
    connection->update();
    std::string line;
    while (connection->nextLine(line)) {
        if (!handleLine(line)) {
            return;  // a new game may start now: the next lines belong to it, read them next time
        }
    }
    if (connection->getState() == ConnectionState::FAILED && !closedByUs && !disconnectReported) {
        events.push_back(NetEvent::DISCONNECTED);
        disconnectReported = true;
    }
}

// Returns false after a rematch message: the GUI starts the new game before the next line is read
bool NetworkPlayer::handleLine(const std::string& line) {
    if (closedByUs) {
        return false;
    }
    NetMessage message;
    if (!Protocol::parse(line, message) || message.type == MessageType::HELLO) {
        reject();  // a broken message (or a second HELLO)
        return false;
    }
    switch (message.type) {
        case MessageType::MOVE:
            if (gameRunning) {
                movesIn.push_back(message);  // checked in pollMove(), on their turn
            }
            break;  // (a move that arrives after the game ended is simply ignored)
        case MessageType::RESIGN:
            if (gameRunning) {
                events.push_back(NetEvent::RESIGNED);
            }
            break;
        case MessageType::DRAW_OFFER: events.push_back(NetEvent::DRAW_OFFERED); break;
        case MessageType::DRAW_ACCEPT: events.push_back(NetEvent::DRAW_ACCEPTED); break;
        case MessageType::DRAW_DECLINE: events.push_back(NetEvent::DRAW_DECLINED); break;
        case MessageType::REMATCH:
            events.push_back(NetEvent::REMATCH_OFFERED);
            return false;
        case MessageType::REMATCH_ACCEPT:
            events.push_back(NetEvent::REMATCH_ACCEPTED);
            return false;
        case MessageType::REMATCH_DECLINE: events.push_back(NetEvent::REMATCH_DECLINED); break;
        default: break;
    }
    return true;
}

void NetworkPlayer::reject() {
    closedByUs = true;
    movesIn.clear();
    theirTurn = false;
    events.push_back(NetEvent::INVALID_MOVE);
    connection->close();
}

NetEvent NetworkPlayer::pollEvent() {
    if (events.empty()) {
        return NetEvent::NONE;
    }
    NetEvent first = events[0];
    events.erase(events.begin());
    return first;
}

void NetworkPlayer::startGame() {
    gameRunning = true;
    theirTurn = false;
    movesIn.clear();
}

void NetworkPlayer::endGame() {
    gameRunning = false;
    theirTurn = false;
    movesIn.clear();
}

void NetworkPlayer::sendResign() {
    connection->send(Protocol::word(MessageType::RESIGN));
}

void NetworkPlayer::offerDraw() {
    connection->send(Protocol::word(MessageType::DRAW_OFFER));
}

void NetworkPlayer::answerDraw(bool accept) {
    connection->send(Protocol::word(accept ? MessageType::DRAW_ACCEPT : MessageType::DRAW_DECLINE));
}

void NetworkPlayer::offerRematch() {
    connection->send(Protocol::word(MessageType::REMATCH));
}

void NetworkPlayer::answerRematch(bool accept) {
    connection->send(Protocol::word(accept ? MessageType::REMATCH_ACCEPT : MessageType::REMATCH_DECLINE));
}

Color NetworkPlayer::getSide() const {
    return side;
}
