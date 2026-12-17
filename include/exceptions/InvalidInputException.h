#pragma once
#include "NurseryException.h"
class InvalidInputException : public NurseryException {
public:
    explicit InvalidInputException(const std::string& msg = "Некорректный ввод") : NurseryException(msg) {}
};
