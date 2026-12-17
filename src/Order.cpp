#include "Order.h"
#include "exceptions/InvalidDataException.h"

#include <iostream>

Order::Order(int id, const std::string& clientName, const std::string& clientPhone,
             const std::string& date)
    : id(id), clientName(clientName), clientPhone(clientPhone), date(date),
      status("НОВЫЙ"), dueDate(""), total(0.0) {
    if (clientName.empty()) throw InvalidDataException("Имя клиента обязательно");
    if (clientPhone.empty()) throw InvalidDataException("Телефон клиента обязателен");
}

void Order::printInfo() const {
    std::cout << "Order ID: " << id << "\nClient: " << clientName
              << "\nPhone: " << clientPhone << "\nDate: " << date
              << "\nStatus: " << status << "\nTotal: " << total
              << "\nDue: " << dueDate
              << "\nItems: " << items.size();
    for (const auto& it : items) {
        std::cout << "\n  Plant " << it.plantId << " x" << it.quantity
                  << " @ " << it.priceAtOrder;
    }
}

void Order::recalcTotal() {
    total = 0.0;
    for (const auto& it : items) {
        total += it.quantity * it.priceAtOrder;
    }
}

bool Order::addItem(const OrderItem& item) {
    for (const auto& it : items) {
        if (it.plantId == item.plantId) return false;
    }
    items.push_back(item);
    recalcTotal();
    return true;
}

bool Order::removeItem(int plantId) {
    for (auto it = items.begin(); it != items.end(); ++it) {
        if (it->plantId == plantId) {
            items.erase(it);
            recalcTotal();
            return true;
        }
    }
    return false;
}

bool Order::advanceStatus() {
    if (status == "НОВЫЙ") { status = "СОБРАН"; return true; }
    if (status == "СОБРАН") { status = "ОТГРУЖЕН"; return true; }
    if (status == "ОТГРУЖЕН") { status = "ВЫПОЛНЕН"; return true; }
    return false;
}

bool Order::cancel() {
    if (status == "НОВЫЙ" || status == "СОБРАН") {
        status = "ОТМЕНЁН";
        return true;
    }
    return false;
}

bool Order::isFulfillableBy(const std::string& date) const {
    if (dueDate.empty()) return true;
    return dueDate <= date;
}

bool Order::isOverdue(const std::string& currentDate) const {
    if (dueDate.empty()) return false;
    if (status != "НОВЫЙ" && status != "СОБРАН") return false;
    return currentDate > dueDate;
}

void Order::writeTo(std::ostream& os) const {
    os << id << ' ' << '"' << clientName << '"' << ' ' << '"' << clientPhone << '"' << ' ' << date << ' '
       << '"' << status << '"' << ' ' << dueDate << ' ' << total << ' ' << items.size();
    for (const auto& it : items) {
        os << ' ' << it.plantId << ' ' << it.varietyId << ' ' << it.quantity << ' ' << it.priceAtOrder;
    }
}
