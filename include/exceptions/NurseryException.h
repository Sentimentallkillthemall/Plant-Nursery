#pragma once

#include <exception>
#include <string>

class NurseryException : public std::exception {
private:
    std::string message;
public:
    explicit NurseryException(const std::string& msg) : message(msg) {}
    const char* what() const noexcept override { return message.c_str(); }
};
