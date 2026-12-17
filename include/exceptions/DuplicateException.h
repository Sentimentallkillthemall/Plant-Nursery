#pragma once
#include "NurseryException.h"
class DuplicateException : public NurseryException {
public:
    explicit DuplicateException(const std::string& msg = "Дубликат") : NurseryException(msg) {}
};
