#pragma once
#include "NurseryException.h"
class InvalidOperationException : public NurseryException {
public:
    explicit InvalidOperationException(const std::string& msg = "Недопустимая операция") : NurseryException(msg) {}
};
