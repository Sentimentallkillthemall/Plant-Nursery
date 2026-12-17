#include "Shrub.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

Shrub::Shrub(int id, int vId, int bId, int lId, double pr, int aM,
             const std::string& hp, const std::string& stat,
             double cD, const std::string& form)
    : Plant(id, vId, bId, lId, pr, aM, hp, stat),
      crownDiameter(cD), growthForm(form) {
    if (crownDiameter < 0.2 || crownDiameter > 3.0) throw InvalidDataException("Диаметр кроны должен быть от 0.2 до 3.0 м");
    if (growthForm != "прямостоячий" && growthForm != "ампельный" && growthForm != "ползучий")
        throw InvalidDataException("Форма роста: прямостоячий, ампельный или ползучий");
}

void Shrub::printInfo() const {
    Plant::printInfo();
    std::cout << "\nCrown diameter: " << crownDiameter
              << "\nGrowth form: " << growthForm;
}

std::string Shrub::careInstructions() const {
    return "Кустарник: формирование кроны, мульчирование почвы, умеренный полив.";
}

std::string Shrub::getType() const {
    return "кустарник";
}

void Shrub::writeTo(std::ostream& os) const {
    Plant::writeTo(os);
    os << ' ' << crownDiameter << ' ' << growthForm;
}

bool Shrub::needsPruning() const {
    return crownDiameter > 1.5;
}

bool Shrub::isSellable(const std::string& currentDate) const {
    return Plant::isSellable(currentDate);
}

double Shrub::requiredSpace() const {
    return crownDiameter > 1.5 ? 2.0 : 1.0;
}

bool Shrub::needsAttention(const std::string& currentDate) const {
    return Plant::needsAttention(currentDate) || needsPruning();
}
