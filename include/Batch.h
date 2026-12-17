#pragma once

#include <string>

class Batch {
private:
    int id;
    int supplierId;
    int varietyId;
    std::string arrivalDate;
    int quantity;
    int defectiveCount;
    double purchaseCost;
    double revenue;
    std::string status;
public:
    Batch(int id, int supplierId, int varietyId, const std::string& arrivalDate,
          int quantity, double purchaseCost);

    void printInfo() const;
    std::string readyDate(int adaptationDays) const;
    bool isReady(const std::string& currentDate, int adaptationDays) const;
    void addDefective(int n);
    void addRevenue(double amount);
    void markSoldOut();
    void writeTo(std::ostream& os) const;

    int getId() const { return id; }
    int getSupplierId() const { return supplierId; }
    int getVarietyId() const { return varietyId; }
    const std::string& getArrivalDate() const { return arrivalDate; }
    int getQuantity() const { return quantity; }
    int getDefectiveCount() const { return defectiveCount; }
    double getPurchaseCost() const { return purchaseCost; }
    double getRevenue() const { return revenue; }
    double getProfit() const { return revenue - purchaseCost; }
    int getGoodCount() const { return quantity - defectiveCount; }
    double getCostPerPlant() const { return quantity > 0 ? purchaseCost / quantity : 0.0; }
    const std::string& getStatus() const { return status; }
    void setStatus(const std::string& s) { status = s; }
};
