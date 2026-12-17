#include "FileManager.h"
#include "Tree.h"
#include "Flower.h"
#include "Shrub.h"
#include "exceptions/InvalidDataException.h"
#include <fstream>
#include <sstream>
#include <iostream>

static std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::stringstream ss(s);
    std::string part;
    while (std::getline(ss, part, delim)) parts.push_back(part);
    return parts;
}

static std::vector<std::string> tokenize(const std::string& s) {
    std::vector<std::string> tokens;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') {
            if (inQuotes && i + 1 < s.size() && s[i + 1] == '"') {
                cur += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ' ' && !inQuotes) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

void FileManager::saveState(const Nursery& nursery, const std::string& filename) {
    std::ofstream out(filename);
    if (!out) throw InvalidDataException("Не удалось открыть файл для записи: " + filename);

    out << "DATE " << nursery.getCurrentDate() << "\n";
    out << "VARIETIES " << nursery.getVarieties().getSize() << "\n";
    for (const auto& v : nursery.getVarieties()) { v.writeTo(out); out << "\n"; }
    out << "LOCATIONS " << nursery.getLocations().getSize() << "\n";
    for (const auto& l : nursery.getLocations()) { l.writeTo(out); out << "\n"; }
    out << "SUPPLIERS " << nursery.getSuppliers().getSize() << "\n";
    for (const auto& s : nursery.getSuppliers()) { s.writeTo(out); out << "\n"; }
    out << "BATCHES " << nursery.getBatches().getSize() << "\n";
    for (const auto& b : nursery.getBatches()) { b.writeTo(out); out << "\n"; }
    out << "PLANTS " << nursery.getPlants().getSize() << "\n";
    for (auto* p : nursery.getPlants()) { p->writeTo(out); out << "\n"; }
    out << "ORDERS " << nursery.getOrders().getSize() << "\n";
    for (const auto& o : nursery.getOrders()) { o.writeTo(out); out << "\n"; }
}

void FileManager::loadState(Nursery& nursery, const std::string& filename) {
    std::ifstream in(filename);
    if (!in) throw InvalidDataException("Не удалось открыть файл для чтения: " + filename);

    Nursery tmp;
    std::string line;

    if (!std::getline(in, line)) throw InvalidDataException("Пустой файл состояния");
    auto dateParts = tokenize(line);
    if (dateParts.size() < 2 || dateParts[0] != "DATE") throw InvalidDataException("Некорректный формат DATE");
    tmp.setCurrentDate(dateParts[1]);

    auto readSection = [&](const std::string& header) -> int {
        if (!std::getline(in, line)) throw InvalidDataException("Ожидалась секция " + header);
        auto parts = tokenize(line);
        if (parts.size() < 2 || parts[0] != header) throw InvalidDataException("Ожидалась секция " + header);
        return std::stoi(parts[1]);
    };

    int nVar = readSection("VARIETIES");
    for (int i = 0; i < nVar; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 8) throw InvalidDataException("Некорректная строка сорта");
        double heightM = 0.0, crownDiameter = 0.0;
        std::string bloomPeriod, growthForm;
        if (p[2] == "дерево" && p.size() >= 9) heightM = std::stod(p[8]);
        else if (p[2] == "цветок" && p.size() >= 9) bloomPeriod = p[8];
        else if (p[2] == "кустарник" && p.size() >= 10) { crownDiameter = std::stod(p[8]); growthForm = p[9]; }
        tmp.addVarietyRaw(std::stoi(p[0]), p[1], p[2], p[3], std::stoi(p[4]), p[5], p[6], std::stod(p[7]),
                          heightM, bloomPeriod, crownDiameter, growthForm);
    }

    int nLoc = readSection("LOCATIONS");
    for (int i = 0; i < nLoc; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 6) throw InvalidDataException("Некорректная строка места");
        int cap = std::stoi(p[3]);
        int occ = std::stoi(p[4]);
        if (cap < 0) throw InvalidDataException("Отрицательная вместимость в файле");
        if (occ < 0) throw InvalidDataException("Отрицательное occupied в файле");
        if (occ > cap) throw InvalidDataException("occupied превышает вместимость в файле");
        tmp.addLocationRaw(std::stoi(p[0]), p[1], p[2], cap, occ, p[5]);
    }

    int nSup = readSection("SUPPLIERS");
    for (int i = 0; i < nSup; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 10) throw InvalidDataException("Некорректная строка поставщика");
        if (p.size() >= 11) {
            tmp.addSupplierRaw(std::stoi(p[0]), p[1], p[2], p[3], p[4], p[5],
                               std::stoi(p[6]), std::stoi(p[7]), std::stoi(p[8]),
                               std::stod(p[9]), std::stod(p[10]));
        } else {
            tmp.addSupplierRaw(std::stoi(p[0]), p[1], p[2], p[3], p[4], "",
                               std::stoi(p[5]), std::stoi(p[6]), std::stoi(p[7]),
                               std::stod(p[8]), std::stod(p[9]));
        }
    }

    int nBatch = readSection("BATCHES");
    for (int i = 0; i < nBatch; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 9) throw InvalidDataException("Некорректная строка партии");
        tmp.addBatchRaw(std::stoi(p[0]), std::stoi(p[1]), std::stoi(p[2]), p[3], std::stoi(p[4]), std::stoi(p[5]), std::stod(p[6]), p[7], std::stod(p[8]));
    }

    int nPlant = readSection("PLANTS");
    for (int i = 0; i < nPlant; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 8) throw InvalidDataException("Некорректная строка растения");
        int id = std::stoi(p[0]);
        int varId = std::stoi(p[1]);
        int batchId = std::stoi(p[2]);
        int locId = std::stoi(p[3]);
        double price = std::stod(p[4]);
        int age = std::stoi(p[5]);
        std::string health = p[6];
        std::string status = p[7];
        if (health == "СПИСАН") {
            health = "ЗДОРОВО";
            status = "СПИСАНО";
        }
        std::string type = tmp.getVarietyType(varId);
        Plant* plant = nullptr;
        if (type == "дерево" && p.size() >= 10) {
            plant = new Tree(id, varId, batchId, locId, price, age, health, status, std::stod(p[8]), p[9]);
        } else if (type == "цветок" && p.size() >= 10) {
            plant = new Flower(id, varId, batchId, locId, price, age, health, status, p[8], p[9]);
        } else if (type == "кустарник" && p.size() >= 10) {
            plant = new Shrub(id, varId, batchId, locId, price, age, health, status, std::stod(p[8]), p[9]);
        } else {
            throw InvalidDataException("Некорректный тип растения или недостающие поля");
        }
        tmp.addPlantRaw(plant);
    }

    int nOrder = readSection("ORDERS");
    for (int i = 0; i < nOrder; ++i) {
        std::getline(in, line);
        auto p = tokenize(line);
        if (p.size() < 8) throw InvalidDataException("Некорректная строка заказа");
        int oid = std::stoi(p[0]);
        std::string client = p[1];
        std::string phone = p[2];
        std::string date = p[3];
        std::string status = p[4];
        std::string due = p[5];
        double total = std::stod(p[6]);
        int itemCount = std::stoi(p[7]);
        std::vector<OrderItem> items;
        for (int j = 0; j < itemCount; ++j) {
            int base = 8 + j * 4;
            if (base + 3 >= static_cast<int>(p.size())) throw InvalidDataException("Некорректные items заказа");
            items.push_back({std::stoi(p[base]), std::stoi(p[base+1]), std::stoi(p[base+2]), std::stod(p[base+3])});
        }
        tmp.addOrderRaw(oid, client, phone, date, status, due, total, items);
    }

    nursery = tmp;
}

void FileManager::writeLog(const std::string& message, const std::string& filename) {
    std::ofstream out(filename, std::ios::app);
    if (!out) return;
    out << message << "\n";
}

void FileManager::createReport(const Nursery& nursery, const std::string& filename) {
    std::ofstream out(filename);
    if (!out) throw InvalidDataException("Не удалось открыть файл отчёта: " + filename);
    out << "   Отчёт питомника   \n";
    out << "Дата: " << nursery.getCurrentDate() << "\n";
    out << "Сортов: " << nursery.getVarieties().getSize() << "\n";
    out << "Мест: " << nursery.getLocations().getSize() << "\n";
    out << "Поставщиков: " << nursery.getSuppliers().getSize() << "\n";
    out << "Партий: " << nursery.getBatches().getSize() << "\n";
    out << "Растений: " << nursery.getPlants().getSize() << "\n";
    out << "Заказов: " << nursery.getOrders().getSize() << "\n";
    out << "Выручка: " << nursery.totalRevenue() << " BYN\n";
    out << "Закупка: " << nursery.totalPurchaseCost() << " BYN\n";
    out << "Прибыль: " << nursery.totalProfit() << " BYN\n";
    out << "\n    Остатки по сортам    \n";
    for (const auto& v : nursery.getVarieties()) {
        int total = 0, ready = 0, adapting = 0;
        for (auto* p : nursery.getPlants()) {
            if (p->getVarietyId() != v.getId()) continue;
            if (p->getStatus() == "ПРОДАНО" || p->getStatus() == "СПИСАНО") continue;
            ++total;
            if (p->getStatus() == "ГОТОВ К ПРОДАЖЕ") ++ready;
            if (p->getStatus() == "АДАПТАЦИЯ") ++adapting;
        }
        out << v.getName() << ": всего " << total << ", готово " << ready << ", адаптация " << adapting << "\n";
    }
}
