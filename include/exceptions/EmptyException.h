#pragma once
#include "NurseryException.h"
class EmptyException : public NurseryException {
public:
    explicit EmptyException(const std::string& msg = "Коллекция пуста") : NurseryException(msg) {}
};
