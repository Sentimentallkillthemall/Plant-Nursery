#include "Supplier.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

Supplier::Supplier(int id, const std::string& name, const std::string& phone,
                   const std::string& email, const std::string& specialization,
                   const std::string& country,
                   double quality, double priceFactor)
    : id(id), name(name), phone(phone), email(email),
      specialization(specialization), country(country), totalBatches(0), totalDefective(0),
      totalPlants(0), quality(quality), priceFactor(priceFactor) {
    if (quality < 0.0 || quality > 1.0)
        throw InvalidDataException("Качество поставщика должно быть 0..1");
    if (priceFactor < 0.8 || priceFactor > 1.5)
        throw InvalidDataException("Наценка поставщика должна быть 0.8..1.5");
}

void Supplier::printInfo() const {
    std::cout << "Supplier ID: " << id << "\nName: " << name
              << "\nPhone: " << phone << "\nEmail: " << email
              << "\nSpecialization: " << specialization
              << "\nCountry: " << country
              << "\nTotal batches: " << totalBatches
              << "\nTotal defective: " << totalDefective
              << "\nTotal plants: " << totalPlants
              << "\nQuality: " << (quality * 100) << "%"
              << "\nPrice factor: " << priceFactor;
}

double Supplier::defectRate() const {
    if (totalPlants == 0) return 0.0;
    return static_cast<double>(totalDefective) / totalPlants;
}

void Supplier::addDelivery(int plantsCount) {
    ++totalBatches;
    totalPlants += plantsCount;
}

void Supplier::addDefective(int n) {
    totalDefective += n;
}

void Supplier::setCounters(int batches, int defective, int plants) {
    totalBatches = batches;
    totalDefective = defective;
    totalPlants = plants;
}

void Supplier::writeTo(std::ostream& os) const {
    os << id << ' ' << '"' << name << '"' << ' ' << phone << ' ' << email << ' '
       << specialization << ' ' << '"' << country << '"' << ' ' << totalBatches << ' ' << totalDefective << ' ' << totalPlants
       << ' ' << quality << ' ' << priceFactor;
}
