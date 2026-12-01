#include "InvalidInputException.h"

InvalidInputException::InvalidInputException(const std::string& message) : message(message) {}

const char* InvalidInputException::what() const noexcept {
    return message.c_str();
}
