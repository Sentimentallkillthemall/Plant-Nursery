#pragma once

#include "exceptions/InvalidInputException.h"
#include <iostream>
#include <string>

inline int readInt() {
    int x;
    if (!(std::cin >> x)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        throw InvalidInputException("Ожидалось целое число");
    }
    return x;
}

inline double readDouble() {
    double x;
    if (!(std::cin >> x)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        throw InvalidInputException("Ожидалось число");
    }
    return x;
}
