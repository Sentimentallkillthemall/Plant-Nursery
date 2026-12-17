#pragma once
#include "NurseryException.h"
class InvalidDataException : public NurseryException {
public:
    explicit InvalidDataException(const std::string& msg = "Некорректные данные") : NurseryException(msg) {}
};
