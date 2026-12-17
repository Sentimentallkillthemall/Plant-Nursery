#include "GrowingLocation.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

GrowingLocation::GrowingLocation(int id, const std::string& name,
                                 const std::string& type, int capacity,
                                 const std::string& lightLevel, double quality)
    : id(id), name(name), type(type), capacity(capacity),
      occupied(0), lightLevel(lightLevel), quality(quality) {
    if (capacity < 0) throw InvalidDataException("Вместимость не может быть отрицательной");
    if (quality < 0.5 || quality > 1.0)
        throw InvalidDataException("Качество места должно быть 0.5..1.0");
    if (lightLevel != "низкая" && lightLevel != "средняя" && lightLevel != "высокая")
        throw InvalidDataException("Освещённость места: низкая, средняя или высокая");
}

void GrowingLocation::printInfo() const {
    std::cout << "Location ID: " << id << "\nName: " << name
              << "\nType: " << type << "\nCapacity: " << capacity
              << "\nOccupied: " << occupied
              << "\nLight level: " << lightLevel
              << "\nQuality: " << (quality * 100) << "%";
}

bool GrowingLocation::canAccept(int n) const {
    if (n < 0) return false;
    return occupied + n <= capacity;
}

bool GrowingLocation::fitsLight(const std::string& requiredLight) const {
    auto level = [](const std::string& s) {
        if (s == "низкая") return 1;
        if (s == "средняя") return 2;
        if (s == "высокая") return 3;
        return 2;
    };
    return level(lightLevel) >= level(requiredLight);
}

void GrowingLocation::occupy(int n) {
    if (n < 0) throw InvalidDataException("occupy: n не может быть отрицательным");
    if (occupied + n > capacity) throw InvalidDataException("occupy: превышена вместимость");
    occupied += n;
}

void GrowingLocation::vacate(int n) {
    if (n < 0) throw InvalidDataException("vacate: n не может быть отрицательным");
    if (n > occupied) throw InvalidDataException("vacate: нельзя освободить больше, чем занято");
    occupied -= n;
}

void GrowingLocation::setOccupied(int n) {
    if (n < 0) throw InvalidDataException("occupied не может быть отрицательным");
    if (n > capacity) throw InvalidDataException("occupied не может превышать вместимость");
    occupied = n;
}

int GrowingLocation::freeSlots() const {
    return capacity - occupied;
}

void GrowingLocation::writeTo(std::ostream& os) const {
    os << id << ' ' << '"' << name << '"' << ' ' << type << ' ' << capacity << ' '
       << occupied << ' ' << lightLevel << ' ' << quality;
}
