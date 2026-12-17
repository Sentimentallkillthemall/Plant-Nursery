#pragma once

#include <string>

class Supplier {
private:
    int id;
    std::string name;
    std::string phone;
    std::string email;
    std::string specialization;
    std::string country;
    int totalBatches;
    int totalDefective;
    int totalPlants;
    double quality;
    double priceFactor;
public:
    Supplier(int id, const std::string& name, const std::string& phone,
             const std::string& email, const std::string& specialization,
             const std::string& country = "",
             double quality = 0.9, double priceFactor = 1.0);

    void printInfo() const;
    double defectRate() const;
    void addDelivery(int plantsCount);
    void addDefective(int n);
    void setCounters(int batches, int defective, int plants);
    void writeTo(std::ostream& os) const;

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getPhone() const { return phone; }
    const std::string& getEmail() const { return email; }
    const std::string& getSpecialization() const { return specialization; }
    const std::string& getCountry() const { return country; }
    int getTotalBatches() const { return totalBatches; }
    int getTotalDefective() const { return totalDefective; }
    int getTotalPlants() const { return totalPlants; }
    double getQuality() const { return quality; }
    double getPriceFactor() const { return priceFactor; }
};
