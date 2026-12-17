#include "Flower.h"
#include "Utils.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

Flower::Flower(int id, int vId, int bId, int lId, double pr, int aM,
               const std::string& hp, const std::string& stat,
               const std::string& bP, const std::string& bC)
    : Plant(id, vId, bId, lId, pr, aM, hp, stat),
      bloomPeriod(bP), bloomColor(bC) {
    if (bloomPeriod.empty()) throw InvalidDataException("Период цветения не может быть пустым");
    if (bloomColor.empty()) throw InvalidDataException("Цвет цветения не может быть пустым");
}

void Flower::printInfo() const {
    Plant::printInfo();
    std::cout << "\nBloom period: " << bloomPeriod
              << "\nBloom color: " << bloomColor;
}

std::string Flower::careInstructions() const {
    return "Цветок: умеренный полив, подкормка в период цветения, защита от сквозняков.";
}

std::string Flower::getType() const {
    return "цветок";
}

void Flower::writeTo(std::ostream& os) const {
    Plant::writeTo(os);
    os << ' ' << bloomPeriod << ' ' << bloomColor;
}

bool Flower::isBlooming(const std::string& currentDate) const {
    int month = 0;
    if (currentDate.size() >= 7) month = std::stoi(currentDate.substr(5, 2));
    if (bloomPeriod == "весна") return month >= 3 && month <= 5;
    if (bloomPeriod == "лето") return month >= 6 && month <= 8;
    if (bloomPeriod == "осень") return month >= 9 && month <= 11;
    if (bloomPeriod == "зима") return month == 12 || month <= 2;
    return true;
}

bool Flower::isSellable(const std::string& currentDate) const {
    return Plant::isSellable(currentDate) && isBlooming(currentDate);
}

double Flower::requiredSpace() const {
    return 1.0;
}

bool Flower::needsAttention(const std::string& currentDate) const {
    return Plant::needsAttention(currentDate) || !isBlooming(currentDate);
}

double Flower::effectivePrice(const std::string& currentDate) const {
    return isBlooming(currentDate) ? price * 1.6 : price;
}
