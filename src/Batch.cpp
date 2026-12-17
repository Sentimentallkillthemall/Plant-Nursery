#include "Batch.h"
#include "Utils.h"

#include <iostream>

Batch::Batch(int id, int supplierId, int varietyId, const std::string& arrivalDate,
             int quantity, double purchaseCost)
    : id(id), supplierId(supplierId), varietyId(varietyId), arrivalDate(arrivalDate),
      quantity(quantity), defectiveCount(0), purchaseCost(purchaseCost),
      revenue(0.0), status("ПРИНЯТА") {}

void Batch::printInfo() const {
    std::cout << "Batch ID: " << id << "\nSupplier ID: " << supplierId
              << "\nVariety ID: " << varietyId
              << "\nArrival: " << arrivalDate << "\nQuantity: " << quantity
              << "\nDefective: " << defectiveCount
              << "\nPurchase cost: " << purchaseCost
              << "\nRevenue: " << revenue
              << "\nProfit: " << (revenue - purchaseCost)
              << "\nStatus: " << status;
}

std::string Batch::readyDate(int adaptationDays) const {
    return addDays(arrivalDate, adaptationDays);
}

bool Batch::isReady(const std::string& currentDate, int adaptationDays) const {
    return !dateBefore(currentDate, readyDate(adaptationDays));
}

void Batch::addDefective(int n) {
    defectiveCount += n;
}

void Batch::addRevenue(double amount) {
    revenue += amount;
}

void Batch::markSoldOut() {
    status = "РАСПРОДАНА";
}

void Batch::writeTo(std::ostream& os) const {
    os << id << ' ' << supplierId << ' ' << varietyId << ' ' << arrivalDate << ' ' << quantity << ' '
       << defectiveCount << ' ' << purchaseCost << ' ' << '"' << status << '"' << ' ' << revenue;
}
