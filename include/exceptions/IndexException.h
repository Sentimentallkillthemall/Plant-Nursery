#pragma once
#include "NurseryException.h"
class IndexException : public NurseryException {
public:
    explicit IndexException(const std::string& msg = "Индекс вне диапазона") : NurseryException(msg) {}
};
