#include "Variety.h"

#include <iostream>

Variety::Variety(int id, const std::string& name, const std::string& plantType,
                 const std::string& color, int adaptationDays, const std::string& lightRequirement,
                 const std::string& preferredLocation, double price,
                 double heightM, const std::string& bloomPeriod,
                 double crownDiameter, const std::string& growthForm)
    : id(id), name(name), plantType(plantType), color(color),
      adaptationDays(adaptationDays), lightRequirement(lightRequirement),
      preferredLocation(preferredLocation), price(price),
      heightM(heightM), bloomPeriod(bloomPeriod),
      crownDiameter(crownDiameter), growthForm(growthForm) {}

void Variety::printInfo() const {
    std::cout << "Variety ID: " << id << "\nName: " << name
              << "\nType: " << plantType << "\nColor: " << color
              << "\nAdaptation days: " << adaptationDays
              << "\nLight requirement: " << lightRequirement
              << "\nPreferred location: " << preferredLocation
              << "\nPrice: " << price;
    if (plantType == "дерево") std::cout << "\nHeight (m): " << heightM;
    if (plantType == "цветок") std::cout << "\nBloom period: " << bloomPeriod;
    if (plantType == "кустарник") std::cout << "\nCrown diameter: " << crownDiameter << "\nGrowth form: " << growthForm;
}

bool Variety::matchesName(const std::string& query) const {
    return name.find(query) != std::string::npos;
}

bool Variety::fitsLocationType(const std::string& type) const {
    return preferredLocation == type;
}

void Variety::writeTo(std::ostream& os) const {
    os << id << ' ' << '"' << name << '"' << ' ' << plantType << ' ' << color << ' '
       << adaptationDays << ' ' << lightRequirement << ' ' << preferredLocation << ' ' << price;
    if (plantType == "дерево") os << ' ' << heightM;
    else if (plantType == "цветок") os << ' ' << bloomPeriod;
    else if (plantType == "кустарник") os << ' ' << crownDiameter << ' ' << growthForm;
}
