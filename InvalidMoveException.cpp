#include "InvalidMoveException.h"

InvalidMoveException::InvalidMoveException(const std::string& message) : message(message) {}

const char* InvalidMoveException::what() const noexcept {
    return message.c_str();
}
