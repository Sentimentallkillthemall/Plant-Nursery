#include "Tree.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

Tree::Tree(int id, int vId, int bId, int lId, double pr, int aM,
           const std::string& hp, const std::string& stat,
           double h, const std::string& light)
    : Plant(id, vId, bId, lId, pr, aM, hp, stat),
      heightM(h), lightRequirement(light) {
    if (heightM < 0.3 || heightM > 5.0) throw InvalidDataException("Высота дерева должна быть от 0.3 до 5.0 м");
    if (lightRequirement != "низкая" && lightRequirement != "средняя" && lightRequirement != "высокая")
        throw InvalidDataException("Освещённость дерева: низкая, средняя или высокая");
}

void Tree::printInfo() const {
    Plant::printInfo();
    std::cout << "\nHeight (m): " << heightM
              << "\nLight requirement: " << lightRequirement;
}

std::string Tree::careInstructions() const {
    return "Дерево: регулярный полив, обрезка кроны, контроль освещённости.";
}

std::string Tree::getType() const {
    return "дерево";
}

void Tree::writeTo(std::ostream& os) const {
    Plant::writeTo(os);
    os << ' ' << heightM << ' ' << lightRequirement;
}

bool Tree::isSellable(const std::string& currentDate) const {
    return Plant::isSellable(currentDate);
}

double Tree::requiredSpace() const {
    return heightM >= 2.0 ? 2.0 : 1.0;
}

bool Tree::needsAttention(const std::string& currentDate) const {
    return Plant::needsAttention(currentDate);
}
