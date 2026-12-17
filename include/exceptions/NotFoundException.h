#pragma once
#include "NurseryException.h"
class NotFoundException : public NurseryException {
public:
    explicit NotFoundException(const std::string& msg = "Элемент не найден") : NurseryException(msg) {}
};
