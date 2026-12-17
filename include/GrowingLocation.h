#pragma once

#include <string>

class GrowingLocation {
private:
    int id;
    std::string name;
    std::string type;
    int capacity;
    int occupied;
    std::string lightLevel;
    double quality;
public:
    GrowingLocation(int id, const std::string& name, const std::string& type,
                    int capacity, const std::string& lightLevel,
                    double quality = 1.0);

    void printInfo() const;
    bool canAccept(int n) const;
    bool fitsLight(const std::string& requiredLight) const;
    void occupy(int n);
    void vacate(int n);
    void setOccupied(int n);
    int freeSlots() const;
    void writeTo(std::ostream& os) const;

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getType() const { return type; }
    int getCapacity() const { return capacity; }
    int getOccupied() const { return occupied; }
    const std::string& getLightLevel() const { return lightLevel; }
    double getQuality() const { return quality; }
};
