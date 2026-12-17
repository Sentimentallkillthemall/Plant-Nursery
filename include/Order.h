#pragma once

#include <string>
#include <vector>

struct OrderItem {
    int plantId;
    int varietyId;
    int quantity;
    double priceAtOrder;
};

class Order {
private:
    int id;
    std::string clientName, clientPhone, date, status, dueDate;
    std::vector<OrderItem> items;
    double total;
public:
    Order(int id, const std::string& clientName, const std::string& clientPhone,
          const std::string& date);

    void printInfo() const;
    void recalcTotal();
    bool addItem(const OrderItem& item);
    bool removeItem(int plantId);
    bool advanceStatus();
    bool cancel();
    bool isFulfillableBy(const std::string& date) const;
    bool isOverdue(const std::string& currentDate) const;
    void writeTo(std::ostream& os) const;

    int getId() const { return id; }
    const std::string& getClientName() const { return clientName; }
    const std::string& getClientPhone() const { return clientPhone; }
    const std::string& getDate() const { return date; }
    const std::string& getStatus() const { return status; }
    const std::string& getDueDate() const { return dueDate; }
    const std::vector<OrderItem>& getItems() const { return items; }
    double getTotal() const { return total; }
    void setStatus(const std::string& s) { status = s; }
    void setDueDate(const std::string& d) { dueDate = d; }
};


