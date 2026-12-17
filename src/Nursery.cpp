#include "Nursery.h"
#include "InvoicePdf.h"
#include "Tree.h"
#include "Flower.h"
#include "Shrub.h"
#include "Utils.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/InvalidOperationException.h"
#include "exceptions/NotFoundException.h"

#include <algorithm>
#include <iostream>
#include <random>

Nursery::Nursery() : currentDate(todayDate()) {}

void Nursery::advanceDays(int n) {
    if (n < 1) throw InvalidDataException("n должно быть >= 1");
    currentDate = addDays(currentDate, n);
    refreshAdaptation();
}

void Nursery::refreshAdaptation() {
    for (auto& batch : batches) {
        const Variety* var = nullptr;
        for (const auto& v : varieties) {
            if (v.getId() == batch.getVarietyId()) { var = &v; break; }
        }
        if (!var) continue;
        if (batch.getStatus() == "РАСПРОДАНА") continue;
        bool lightMismatch = false;
        bool typeMismatch = false;
        for (auto* p : plants) {
            if (p->getBatchId() != batch.getId()) continue;
            if (p->getStatus() != "АДАПТАЦИЯ") continue;
            for (const auto& loc : locations) {
                if (loc.getId() == p->getLocationId()) {
                    if (!loc.fitsLight(var->getLightRequirement())) lightMismatch = true;
                    if (!var->fitsLocationType(loc.getType())) typeMismatch = true;
                    break;
                }
            }
        }
        double factor = 1.0;
        if (lightMismatch) factor *= 0.7;
        if (typeMismatch) factor *= 0.8;
        int effectiveDays = static_cast<int>(var->getAdaptationDays() / factor + 0.5);
        if (batch.isReady(currentDate, effectiveDays)) {
            batch.setStatus("ГОТОВА К ПРОДАЖЕ");
            for (auto* p : plants) {
                if (p->getBatchId() == batch.getId() && p->getStatus() == "АДАПТАЦИЯ") {
                    p->setStatus("ГОТОВ К ПРОДАЖЕ");
                }
            }
        } else {
            batch.setStatus("В АДАПТАЦИИ");
        }
    }
}

void Nursery::addVariety(const std::string& name, const std::string& plantType,
                         const std::string& color, int adaptationDays,
                         const std::string& lightRequirement, const std::string& preferredLocation,
                         double price, double heightM, const std::string& bloomPeriod,
                         double crownDiameter, const std::string& growthForm) {
    if (price < 0) throw InvalidDataException("Цена не может быть отрицательной");
    if (plantType != "дерево" && plantType != "цветок" && plantType != "кустарник")
        throw InvalidDataException("Тип растения: дерево, цветок или кустарник");
    if (plantType == "дерево" && (heightM < 0.3 || heightM > 5.0))
        throw InvalidDataException("Высота дерева должна быть от 0.3 до 5.0 м");
    if (plantType == "цветок" && bloomPeriod != "весна" && bloomPeriod != "лето"
        && bloomPeriod != "осень" && bloomPeriod != "зима")
        throw InvalidDataException("Период цветения: весна, лето, осень или зима");
    if (plantType == "кустарник") {
        if (crownDiameter < 0.2 || crownDiameter > 3.0)
            throw InvalidDataException("Диаметр кроны должен быть от 0.2 до 3.0 м");
        if (growthForm != "прямостоячий" && growthForm != "ампельный" && growthForm != "ползучий")
            throw InvalidDataException("Форма роста: прямостоячий, ампельный или ползучий");
    }
    varieties.add(Variety(nextVarietyId++, name, plantType, color,
                          adaptationDays, lightRequirement, preferredLocation, price,
                          heightM, bloomPeriod, crownDiameter, growthForm));
}

void Nursery::updateVariety(int varietyId, const std::string& name, const std::string& color,
                            int adaptationDays, const std::string& lightRequirement,
                            const std::string& preferredLocation, double price,
                            double heightM, const std::string& bloomPeriod,
                            double crownDiameter, const std::string& growthForm) {
    Variety* var = nullptr;
    for (auto& v : varieties) if (v.getId() == varietyId) { var = &v; break; }
    if (!var) throw NotFoundException("Сорт не найден");
    if (price < 0) throw InvalidDataException("Цена не может быть отрицательной");
    if (var->getPlantType() == "дерево" && (heightM < 0.3 || heightM > 5.0))
        throw InvalidDataException("Высота дерева должна быть от 0.3 до 5.0 м");
    if (var->getPlantType() == "цветок" && bloomPeriod != "весна" && bloomPeriod != "лето"
        && bloomPeriod != "осень" && bloomPeriod != "зима")
        throw InvalidDataException("Период цветения: весна, лето, осень или зима");
    if (var->getPlantType() == "кустарник") {
        if (crownDiameter < 0.2 || crownDiameter > 3.0)
            throw InvalidDataException("Диаметр кроны должен быть от 0.2 до 3.0 м");
        if (growthForm != "прямостоячий" && growthForm != "ампельный" && growthForm != "ползучий")
            throw InvalidDataException("Форма роста: прямостоячий, ампельный или ползучий");
    }
    var->setName(name);
    var->setColor(color);
    var->setAdaptationDays(adaptationDays);
    var->setLightRequirement(lightRequirement);
    var->setPreferredLocation(preferredLocation);
    var->setPrice(price);
    var->setHeightM(heightM);
    var->setBloomPeriod(bloomPeriod);
    var->setCrownDiameter(crownDiameter);
    var->setGrowthForm(growthForm);
}

void Nursery::addLocation(const std::string& name, const std::string& type,
                          int capacity, const std::string& lightLevel) {
    if (capacity < 0) throw InvalidDataException("Вместимость не может быть отрицательной");
    locations.add(GrowingLocation(nextLocationId++, name, type, capacity, lightLevel));
}

bool Nursery::removeLocation(int locationId) {
    for (int i = 0; i < locations.getSize(); ++i) {
        if (locations.get(i).getId() == locationId) {
            if (locations.get(i).getOccupied() > 0)
                throw InvalidOperationException("Нельзя удалить место: оно занято растениями");
            locations.remove(i);
            return true;
        }
    }
    throw NotFoundException("Место не найдено");
}

void Nursery::addSupplier(const std::string& name, const std::string& phone,
                          const std::string& email, const std::string& specialization,
                          const std::string& country,
                          double quality, double priceFactor) {
    if (!isValidPhone(phone)) {
        throw InvalidDataException("Неверный формат телефона. Пример: +34-91-555-01-23");
    }
    suppliers.add(Supplier(nextSupplierId++, name, phone, email, specialization, country, quality, priceFactor));
}

void Nursery::registerArrival(int supplierId, int varietyId, int quantity, double purchaseCost) {
    registerArrival(supplierId, varietyId, quantity, purchaseCost, -1);
}

void Nursery::registerArrival(int supplierId, int varietyId, int quantity, double purchaseCost, int locationId) {
    if (quantity <= 0) throw InvalidDataException("Количество должно быть > 0");
    if (purchaseCost < 0) throw InvalidDataException("Стоимость не может быть отрицательной");
    const Variety* var = nullptr;
    for (const auto& v : varieties) {
        if (v.getId() == varietyId) { var = &v; break; }
    }
    if (!var) throw NotFoundException("Сорт не найден");
    Supplier* sup = nullptr;
    for (auto& s : suppliers) {
        if (s.getId() == supplierId) { sup = &s; break; }
    }
    if (!sup) throw NotFoundException("Поставщик не найден");

    static std::mt19937 rng{std::random_device{}()};
    std::normal_distribution<double> dist(0.0, 0.05);
    double actualQuality = sup->getQuality() + dist(rng);
    if (actualQuality < 0.0) actualQuality = 0.0;
    if (actualQuality > 1.0) actualQuality = 1.0;
    int defectiveCount = static_cast<int>(quantity * (1.0 - actualQuality) + 0.5);
    int healthyCount = quantity - defectiveCount;

    if (locationId == -1) {
        int freeTotal = 0;
        for (const auto& loc : locations) {
            if (var->fitsLocationType(loc.getType())) freeTotal += loc.freeSlots();
        }
        if (healthyCount > freeTotal) {
            throw InvalidOperationException("Недостаточно свободного места: нужно " + std::to_string(healthyCount) +
                                            ", свободно " + std::to_string(freeTotal) +
                                            " (тип места: " + var->getPreferredLocation() + ")");
        }
    } else {
        const GrowingLocation* loc = nullptr;
        for (const auto& l : locations) {
            if (l.getId() == locationId) { loc = &l; break; }
        }
        if (!loc) throw NotFoundException("Место не найдено");
        if (healthyCount > loc->freeSlots()) {
            throw InvalidOperationException("Недостаточно свободного места в месте \"" + loc->getName() +
                                            "\": нужно " + std::to_string(healthyCount) +
                                            ", свободно " + std::to_string(loc->freeSlots()));
        }
    }
    double effectiveCost = purchaseCost * sup->getPriceFactor();
    int batchId = nextBatchId++;
    batches.add(Batch(batchId, supplierId, varietyId, currentDate, quantity, effectiveCost));
    sup->addDelivery(quantity);
    if (defectiveCount > 0) {
        for (auto& b : batches) if (b.getId() == batchId) { b.addDefective(defectiveCount); break; }
        sup->addDefective(defectiveCount);
    }

    double pricePerPlant = var->getPrice();
    for (int i = 0; i < quantity; ++i) {
        int pid = nextPlantId++;
        bool isDefective = i >= quantity - defectiveCount;
        const char* status = isDefective ? "СПИСАНО" : "АДАПТАЦИЯ";
        Plant* p = nullptr;
        if (var->getPlantType() == "дерево") {
            p = new Tree(pid, varietyId, batchId, -1, pricePerPlant, 12,
                         "ЗДОРОВО", status, var->getHeightM(), var->getLightRequirement());
        } else if (var->getPlantType() == "цветок") {
            p = new Flower(pid, varietyId, batchId, -1, pricePerPlant, 6,
                           "ЗДОРОВО", status, var->getBloomPeriod(), var->getColor());
        } else {
            p = new Shrub(pid, varietyId, batchId, -1, pricePerPlant, 18,
                          "ЗДОРОВО", status, var->getCrownDiameter(), var->getGrowthForm());
        }
        plants.add(p);
    }

    if (locationId == -1) autoPlace(batchId);
    else placeAt(batchId, locationId);
    refreshAdaptation();
    InvoicePdf::createInvoice(*this, batchId, "invoices/invoice_" + std::to_string(batchId) + ".pdf");
}

void Nursery::placeAt(int batchId, int locationId) {
    GrowingLocation* loc = nullptr;
    for (auto& l : locations) {
        if (l.getId() == locationId) { loc = &l; break; }
    }
    if (!loc) throw NotFoundException("Место не найдено");
    std::vector<Plant*> unplaced;
    for (auto* p : plants) {
        if (p->getBatchId() == batchId && p->getLocationId() == -1 && p->getStatus() != "СПИСАНО") {
            unplaced.push_back(p);
        }
    }
    int toPlace = std::min(loc->freeSlots(), static_cast<int>(unplaced.size()));
    for (int i = 0; i < toPlace; ++i) {
        unplaced[i]->setLocationId(loc->getId());
    }
    loc->occupy(toPlace);
}

void Nursery::autoPlace(int batchId) {
    const Batch* batch = nullptr;
    for (const auto& b : batches) {
        if (b.getId() == batchId) { batch = &b; break; }
    }
    if (!batch) return;

    const Variety* var = nullptr;
    for (const auto& v : varieties) {
        if (v.getId() == batch->getVarietyId()) { var = &v; break; }
    }
    if (!var) return;

    std::vector<Plant*> unplaced;
    for (auto* p : plants) {
        if (p->getBatchId() == batchId && p->getLocationId() == -1 && p->getStatus() != "СПИСАНО") {
            unplaced.push_back(p);
        }
    }
    if (unplaced.empty()) return;

    std::vector<GrowingLocation*> candidates;
    for (auto& loc : locations) {
        if (var->fitsLocationType(loc.getType()) && loc.freeSlots() > 0
            && loc.fitsLight(var->getLightRequirement())) {
            candidates.push_back(&loc);
        }
    }
    auto lightRank = [](const GrowingLocation* l) {
        if (l->getLightLevel() == "высокая") return 3;
        if (l->getLightLevel() == "средняя") return 2;
        return 1;
    };
    std::sort(candidates.begin(), candidates.end(),
              [&](const GrowingLocation* a, const GrowingLocation* b) {
                  int la = lightRank(a), lb = lightRank(b);
                  if (la != lb) return la < lb;
                  return a->freeSlots() > b->freeSlots();
              });
    if (candidates.empty()) throw InvalidOperationException("Нет свободного места типа " + var->getPreferredLocation()
                                                            + " с подходящей освещённостью");

    size_t idx = 0;
    for (auto* loc : candidates) {
        if (idx >= unplaced.size()) break;
        int slots = loc->freeSlots();
        int toPlace = 0;
        while (idx + static_cast<size_t>(toPlace) < unplaced.size()
               && toPlace < slots
               && unplaced[idx + static_cast<size_t>(toPlace)]->requiredSpace() <= 1.0) {
            ++toPlace;
        }
        if (toPlace == 0 && idx < unplaced.size() && unplaced[idx]->requiredSpace() > 1.0) {
            toPlace = std::min(slots, static_cast<int>(unplaced.size() - idx));
        }
        for (int i = 0; i < toPlace; ++i) {
            unplaced[idx + i]->setLocationId(loc->getId());
        }
        loc->occupy(toPlace);
        idx += static_cast<size_t>(toPlace);
    }
    if (idx < unplaced.size()) {
        throw InvalidOperationException("Не удалось разместить все растения партии: размещено " +
                                        std::to_string(idx) + " из " + std::to_string(unplaced.size()));
    }
}

int Nursery::createOrder(const std::string& clientName, const std::string& clientPhone,
                         const std::vector<OrderItem>& items) {
    if (clientName.empty()) throw InvalidDataException("Имя клиента обязательно");
    if (clientPhone.empty()) throw InvalidDataException("Телефон клиента обязателен");
    if (!isValidPhone(clientPhone)) {
        throw InvalidDataException("Неверный формат телефона. Пример: +375-29-123-45-67");
    }
    if (items.empty()) throw InvalidDataException("Заказ должен содержать хотя бы одно растение");
    std::vector<Plant*> plantsToReserve;
    plantsToReserve.reserve(items.size());
    for (const auto& item : items) {
        Plant* p = findPlant(item.plantId);
        if (!p) throw NotFoundException("Растение не найдено");
        if (p->getStatus() == "ЗАРЕЗЕРВИРОВАН")
            throw InvalidOperationException("Растение уже зарезервировано");
        if (!p->isSellable(currentDate))
            throw InvalidOperationException("Растение не готово к продаже");
        plantsToReserve.push_back(p);
    }
    int orderId = nextOrderId++;
    Order order(orderId, clientName, clientPhone, currentDate);
    order.setDueDate(addDays(currentDate, 10));
    for (size_t i = 0; i < items.size(); ++i) {
        OrderItem oi = items[i];
        oi.priceAtOrder = plantsToReserve[i]->effectivePrice(currentDate);
        order.addItem(oi);
        plantsToReserve[i]->setStatus("ЗАРЕЗЕРВИРОВАН");
    }
    orders.add(order);
    return orderId;
}

int Nursery::createOrderByVariety(const std::string& clientName, const std::string& clientPhone,
                                  int varietyId, int quantity) {
    if (clientName.empty()) throw InvalidDataException("Имя клиента обязательно");
    if (clientPhone.empty()) throw InvalidDataException("Телефон клиента обязателен");
    if (!isValidPhone(clientPhone)) {
        throw InvalidDataException("Неверный формат телефона. Пример: +375-29-123-45-67");
    }
    if (quantity <= 0) throw InvalidDataException("Количество должно быть > 0");
    std::vector<OrderItem> items;
    int found = 0;
    for (auto* p : plants) {
        if (found >= quantity) break;
        if (p->getVarietyId() != varietyId) continue;
        if (!p->isSellable(currentDate)) continue;
        items.push_back({p->getId(), varietyId, 1, p->effectivePrice(currentDate)});
        ++found;
    }
    if (found < quantity)
        throw InvalidOperationException("Недостаточно готовых растений сорта: нужно " +
            std::to_string(quantity) + ", доступно " + std::to_string(found));
    return createOrder(clientName, clientPhone, items);
}

std::vector<Nursery::VarietyStock> Nursery::stockByVariety() const {
    std::vector<VarietyStock> result;
    for (const auto& v : varieties) {
        VarietyStock s{v.getId(), 0, 0, 0, 0, 0};
        for (auto* p : plants) {
            if (p->getVarietyId() != v.getId()) continue;
            if (p->getStatus() == "ПРОДАНО") { ++s.sold; continue; }
            if (p->getStatus() == "СПИСАНО") continue;
            ++s.total;
            if (p->getStatus() == "ГОТОВ К ПРОДАЖЕ") ++s.ready;
            if (p->getStatus() == "АДАПТАЦИЯ") ++s.adapting;
            if (p->getStatus() == "ЗАРЕЗЕРВИРОВАН") ++s.reserved;
        }
        result.push_back(s);
    }
    return result;
}

bool Nursery::advanceOrder(int orderId) {
    for (auto& order : orders) {
        if (order.getId() != orderId) continue;
        bool ok = order.advanceStatus();
        if (ok && order.getStatus() == "ВЫПОЛНЕН") {
            for (const auto& item : order.getItems()) {
                Plant* p = findPlant(item.plantId);
                if (p) {
                    p->markSold();
                    for (auto& batch : batches) {
                        if (batch.getId() == p->getBatchId()) {
                            batch.addRevenue(item.priceAtOrder * item.quantity);
                            break;
                        }
                    }
                    for (auto& loc : locations) {
                        if (loc.getId() == p->getLocationId()) {
                            loc.vacate(1);
                            break;
                        }
                    }
                }
            }
            // Партия становится РАСПРОДАНА, если все её растения проданы или списаны
            for (auto& batch : batches) {
                bool allGone = true;
                bool hasAny = false;
                for (auto* p : plants) {
                    if (p->getBatchId() != batch.getId()) continue;
                    hasAny = true;
                    if (p->getStatus() != "ПРОДАНО" && p->getStatus() != "СПИСАНО") {
                        allGone = false;
                        break;
                    }
                }
                if (hasAny && allGone) batch.markSoldOut();
            }
        }
        return ok;
    }
    return false;
}

bool Nursery::cancelOrder(int orderId) {
    for (auto& order : orders) {
        if (order.getId() != orderId) continue;
        bool ok = order.cancel();
        if (ok) {
            for (const auto& item : order.getItems()) {
                Plant* p = findPlant(item.plantId);
                if (p && p->getStatus() == "ЗАРЕЗЕРВИРОВАН") {
                    p->setStatus("ГОТОВ К ПРОДАЖЕ");
                }
            }
        }
        return ok;
    }
    return false;
}

bool Nursery::writeOff(int plantId) {
    Plant* p = findPlant(plantId);
    if (!p) return false;
    if (p->getStatus() == "ПРОДАНО") return false;
    if (p->getStatus() == "СПИСАНО") return false;
    p->setStatus("СПИСАНО");
    for (auto& batch : batches) {
        if (batch.getId() == p->getBatchId()) {
            batch.addDefective(1);
            break;
        }
    }
    for (auto& batch : batches) {
        if (batch.getId() == p->getBatchId()) {
            for (auto& sup : suppliers) {
                if (sup.getId() == batch.getSupplierId()) {
                    sup.addDefective(1);
                    break;
                }
            }
            break;
        }
    }
    for (auto& loc : locations) {
        if (loc.getId() == p->getLocationId()) {
            loc.vacate(1);
            break;
        }
    }
    return true;
}

void Nursery::alerts() const {
    std::cout << "=== АЛЕРТЫ ===\n";
    for (const auto& loc : locations) {
        if (loc.getCapacity() > 0 &&
            static_cast<double>(loc.getOccupied()) / loc.getCapacity() >= 0.9) {
            std::cout << "Место " << loc.getName() << " заполнено на 90%+\n";
        }
    }
    for (auto* p : plants) {
        if (p->needsAttention(currentDate)) {
            std::cout << "Растение " << p->getId() << " (" << p->getType() << ") требует внимания\n";
        }
        if (p->getLocationId() == -1 && p->getStatus() != "ПРОДАНО" && p->getStatus() != "СПИСАНО") {
            std::cout << "Растение " << p->getId() << " не размещено\n";
        }
    }
    for (const auto& sup : suppliers) {
        if (sup.getQuality() < 0.7) {
            std::cout << "Поставщик " << sup.getName() << ": Низкое качество ("
                      << (sup.getQuality() * 100) << "%)\n";
        }
        if (sup.getTotalPlants() >= 10 && sup.defectRate() > 0.2) {
            std::cout << "Поставщик " << sup.getName() << ": Высокий процент брака ("
                      << (sup.defectRate() * 100) << "%)\n";
        }
    }
    for (const auto& order : orders) {
        if (order.isOverdue(currentDate)) {
            std::cout << "Заказ " << order.getId() << " просрочен (срок: "
                      << order.getDueDate() << ", клиент: " << order.getClientName() << ")\n";
        }
    }
}

void Nursery::stockReport() const {
    std::cout << "=== ОСТАТКИ ===\n";
    for (const auto& v : varieties) {
        int total = 0, ready = 0, adapting = 0;
        for (auto* p : plants) {
            if (p->getVarietyId() != v.getId()) continue;
            if (p->getStatus() == "ПРОДАНО" || p->getStatus() == "СПИСАНО") continue;
            ++total;
            if (p->getStatus() == "ГОТОВ К ПРОДАЖЕ") ++ready;
            if (p->getStatus() == "АДАПТАЦИЯ") ++adapting;
        }
        std::cout << v.getName() << ": всего " << total
                  << ", готово " << ready << ", адаптация " << adapting << "\n";
    }
}

Plant* Nursery::findPlant(int id) const {
    for (auto* p : plants) {
        if (p->getId() == id) return p;
    }
    return nullptr;
}

std::vector<Plant*> Nursery::filterPlants(const std::string& type, int varietyId,
                                          int locationId, const std::string& status) const {
    std::vector<Plant*> result;
    for (auto* p : plants) {
        if (!type.empty() && p->getType() != type) continue;
        if (varietyId != -1 && p->getVarietyId() != varietyId) continue;
        if (locationId != -1 && p->getLocationId() != locationId) continue;
        if (!status.empty() && p->getStatus() != status) continue;
        result.push_back(p);
    }
    return result;
}

std::vector<Plant*> Nursery::sortedPlants(PlantSort sort) const {
    std::vector<Plant*> result;
    result.reserve(plants.getSize());
    for (auto* p : plants) result.push_back(p);

    auto byId = [](const Plant* a, const Plant* b) { return a->getId() < b->getId(); };
    switch (sort) {
        case PlantSort::ById:
            std::sort(result.begin(), result.end(), byId);
            break;
        case PlantSort::ByPriceAsc:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getPrice() != b->getPrice()) return a->getPrice() < b->getPrice();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByPriceDesc:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getPrice() != b->getPrice()) return a->getPrice() > b->getPrice();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByAgeAsc:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getAgeMonths() != b->getAgeMonths()) return a->getAgeMonths() < b->getAgeMonths();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByAgeDesc:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getAgeMonths() != b->getAgeMonths()) return a->getAgeMonths() > b->getAgeMonths();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByVariety:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getVarietyId() != b->getVarietyId()) return a->getVarietyId() < b->getVarietyId();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByStatus:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getStatus() != b->getStatus()) return a->getStatus() < b->getStatus();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByHealth:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getHealth() != b->getHealth()) return a->getHealth() < b->getHealth();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByLocation:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getLocationId() != b->getLocationId()) return a->getLocationId() < b->getLocationId();
                return a->getId() < b->getId();
            });
            break;
        case PlantSort::ByBatch:
            std::sort(result.begin(), result.end(), [](const Plant* a, const Plant* b) {
                if (a->getBatchId() != b->getBatchId()) return a->getBatchId() < b->getBatchId();
                return a->getId() < b->getId();
            });
            break;
    }
    return result;
}

void Nursery::clearAll() {
    for (auto* p : plants) delete p;
    plants.clear();
}

double Nursery::totalRevenue() const {
    double sum = 0.0;
    for (const auto& b : batches) sum += b.getRevenue();
    return sum;
}

double Nursery::totalPurchaseCost() const {
    double sum = 0.0;
    for (const auto& b : batches) sum += b.getPurchaseCost();
    return sum;
}

double Nursery::totalProfit() const {
    return totalRevenue() - totalPurchaseCost();
}

void Nursery::addVarietyRaw(int id, const std::string& name, const std::string& plantType,
                            const std::string& color, int adaptationDays, const std::string& lightRequirement,
                            const std::string& preferredLocation, double price,
                            double heightM, const std::string& bloomPeriod,
                            double crownDiameter, const std::string& growthForm) {
    varieties.add(Variety(id, name, plantType, color, adaptationDays, lightRequirement, preferredLocation, price,
                          heightM, bloomPeriod, crownDiameter, growthForm));
    if (id >= nextVarietyId) nextVarietyId = id + 1;
}

void Nursery::addLocationRaw(int id, const std::string& name, const std::string& type,
                             int capacity, int occupied, const std::string& lightLevel) {
    GrowingLocation loc(id, name, type, capacity, lightLevel);
    loc.setOccupied(occupied);
    locations.add(loc);
    if (id >= nextLocationId) nextLocationId = id + 1;
}

void Nursery::addSupplierRaw(int id, const std::string& name, const std::string& phone,
                             const std::string& email, const std::string& specialization,
                             const std::string& country,
                             int totalBatches, int totalDefective, int totalPlants,
                             double quality, double priceFactor) {
    Supplier s(id, name, phone, email, specialization, country, quality, priceFactor);
    s.setCounters(totalBatches, totalDefective, totalPlants);
    suppliers.add(s);
    if (id >= nextSupplierId) nextSupplierId = id + 1;
}

void Nursery::addBatchRaw(int id, int supplierId, int varietyId, const std::string& arrivalDate, int quantity, int defective, double cost, const std::string& status, double revenue) {
    Batch b(id, supplierId, varietyId, arrivalDate, quantity, cost);
    b.setStatus(status);
    for (int i = 0; i < defective; ++i) b.addDefective(1);
    if (revenue > 0.0) b.addRevenue(revenue);
    batches.add(b);
    if (id >= nextBatchId) nextBatchId = id + 1;
}

void Nursery::addPlantRaw(Plant* p) {
    plants.add(p);
    if (p->getId() >= nextPlantId) nextPlantId = p->getId() + 1;
}

void Nursery::addOrderRaw(int id, const std::string& client, const std::string& phone, const std::string& date, const std::string& status, const std::string& due, double total, const std::vector<OrderItem>& items) {
    Order o(id, client, phone, date);
    o.setStatus(status);
    o.setDueDate(due);
    for (const auto& it : items) o.addItem(it);
    orders.add(o);
    if (id >= nextOrderId) nextOrderId = id + 1;
}

std::string Nursery::getVarietyType(int varietyId) const {
    for (const auto& v : varieties) {
        if (v.getId() == varietyId) return v.getPlantType();
    }
    return "";
}
