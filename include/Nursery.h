#pragma once

#include "Plant.h"
#include "Variety.h"
#include "Batch.h"
#include "GrowingLocation.h"
#include "Supplier.h"
#include "Order.h"
#include "Collection.h"

#include <string>
#include <vector>

class Nursery {
private:
    Collection<Plant*> plants;
    Collection<Variety> varieties;
    Collection<Batch> batches;
    Collection<GrowingLocation> locations;
    Collection<Supplier> suppliers;
    Collection<Order> orders;
    std::string currentDate;
    int nextPlantId = 1, nextOrderId = 1, nextBatchId = 1;
    int nextVarietyId = 1, nextLocationId = 1, nextSupplierId = 1;
public:
    Nursery();

    void advanceDays(int n);
    void refreshAdaptation();

    void addVariety(const std::string& name, const std::string& plantType,
                    const std::string& color, int adaptationDays,
                    const std::string& lightRequirement, const std::string& preferredLocation,
                    double price = 0.0, double heightM = 0.0,
                    const std::string& bloomPeriod = "", double crownDiameter = 0.0,
                    const std::string& growthForm = "");
    void updateVariety(int varietyId, const std::string& name, const std::string& color,
                       int adaptationDays, const std::string& lightRequirement,
                       const std::string& preferredLocation, double price,
                       double heightM, const std::string& bloomPeriod,
                       double crownDiameter, const std::string& growthForm);
    void addLocation(const std::string& name, const std::string& type,
                     int capacity, const std::string& lightLevel);
    bool removeLocation(int locationId);
    void addSupplier(const std::string& name, const std::string& phone,
                     const std::string& email, const std::string& specialization,
                     const std::string& country = "",
                     double quality = 0.9, double priceFactor = 1.0);

    void registerArrival(int supplierId, int varietyId, int quantity, double purchaseCost);
    void registerArrival(int supplierId, int varietyId, int quantity, double purchaseCost, int locationId);
    void autoPlace(int batchId);
    void placeAt(int batchId, int locationId);

    int createOrder(const std::string& clientName, const std::string& clientPhone,
                    const std::vector<OrderItem>& items);
    int createOrderByVariety(const std::string& clientName, const std::string& clientPhone,
                             int varietyId, int quantity);
    bool advanceOrder(int orderId);
    bool cancelOrder(int orderId);
    bool writeOff(int plantId);

    void alerts() const;
    void stockReport() const;
    double totalRevenue() const;
    double totalPurchaseCost() const;
    double totalProfit() const;

    Plant* findPlant(int id) const;
    std::vector<Plant*> filterPlants(const std::string& type, int varietyId,
                                     int locationId, const std::string& status) const;
    enum class PlantSort {
        ById,
        ByPriceAsc,
        ByPriceDesc,
        ByAgeAsc,
        ByAgeDesc,
        ByVariety,
        ByStatus,
        ByHealth,
        ByLocation,
        ByBatch
    };
    std::vector<Plant*> sortedPlants(PlantSort sort) const;
    struct VarietyStock {
        int varietyId;
        int total, ready, adapting, reserved, sold;
    };
    std::vector<VarietyStock> stockByVariety() const;

    void clearAll();

    void setCurrentDate(const std::string& d) { currentDate = d; }
    void addVarietyRaw(int id, const std::string& name, const std::string& plantType,
                       const std::string& color, int adaptationDays, const std::string& lightRequirement,
                       const std::string& preferredLocation, double price,
                       double heightM = 0.0, const std::string& bloomPeriod = "",
                       double crownDiameter = 0.0, const std::string& growthForm = "");
    void addLocationRaw(int id, const std::string& name, const std::string& type,
                        int capacity, int occupied, const std::string& lightLevel);
    void addSupplierRaw(int id, const std::string& name, const std::string& phone,
                        const std::string& email, const std::string& specialization,
                        const std::string& country,
                        int totalBatches, int totalDefective, int totalPlants,
                        double quality, double priceFactor);
    void addBatchRaw(int id, int supplierId, int varietyId, const std::string& arrivalDate, int quantity, int defective, double cost, const std::string& status, double revenue = 0.0);
    void addPlantRaw(Plant* p);
    void addOrderRaw(int id, const std::string& client, const std::string& phone, const std::string& date, const std::string& status, const std::string& due, double total, const std::vector<OrderItem>& items);
    std::string getVarietyType(int varietyId) const;

    const Collection<Plant*>& getPlants() const { return plants; }
    const Collection<Variety>& getVarieties() const { return varieties; }
    const Collection<Batch>& getBatches() const { return batches; }
    const Collection<GrowingLocation>& getLocations() const { return locations; }
    const Collection<Supplier>& getSuppliers() const { return suppliers; }
    const Collection<Order>& getOrders() const { return orders; }
    const std::string& getCurrentDate() const { return currentDate; }
};
