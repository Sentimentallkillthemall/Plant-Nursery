#include "Plant.h"

Plant::Plant(int id_, int vId, int bId, int lId, double pr, int aM,
    const std::string &hp, const std::string &stat) : id(id_),
    varietyId(vId), batchId(bId), locationId(lId), price(pr), ageMonths(aM),
    health(hp), status(stat) {} 


void Plant::printInfo() const{
    std::cout << "ID:" << id << '\n' << "Variety ID: " << varietyId << '\n'
    << "Batch ID: " << batchId << '\n' << "Location ID" << locationId << '\n'
    << "Price: " << price << '\n' << "Age Months: " << ageMonths << '\n'
    << "Health: " << health << '\n' << "Status: " << status;
}

Plant::~Plant() {}

void Plant::writeTo(std::ostream& os) const {
    os << id << ' ' << varietyId << ' ' << batchId << ' ' << locationId << ' '
       << price << ' ' << ageMonths << ' ' << '"' << health << '"' << ' ' << '"' << status << '"';
}

std::string Plant::careInstructions() const {
    return "Общий уход: полив по мере высыхания почвы, защита от прямых солнечных лучей.";
}

bool Plant::isSellable(const std::string& currentDate) const {
    (void)currentDate;
    return status == "ГОТОВ К ПРОДАЖЕ" && health == "ЗДОРОВО";
}

double Plant::requiredSpace() const {
    return 1.0;
}

bool Plant::needsAttention(const std::string& currentDate) const {
    (void)currentDate;
    return health == "КАРАНТИН";
}

double Plant::effectivePrice(const std::string& currentDate) const {
    (void)currentDate;
    return price;
}

bool Plant::quarantine() {
    if (status == "ПРОДАНО" || status == "СПИСАНО") return false;
    health = "КАРАНТИН";
    return true;
}

bool Plant::releaseFromQuarantine() {
    if (health != "КАРАНТИН") return false;
    health = "ЗДОРОВО";
    return true;
}

bool Plant::markSold() {
    if (status != "ЗАРЕЗЕРВИРОВАН" || health != "ЗДОРОВО") return false;
    status = "ПРОДАНО";
    return true;
}

std::ostream& operator<<(std::ostream& os, const Plant& p) {
    os << p.id << ';' << p.varietyId << ';' << p.batchId << ';' << p.locationId << ';'
       << p.price << ';' << p.ageMonths << ';' << p.health << ';' << p.status;
    return os;
}

std::istream& operator>>(std::istream& is, Plant& p) {
    char sep;
    if (!(is >> p.id)) return is;
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.varietyId)) return is;
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.batchId)) return is;
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.locationId)) return is;
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.price)) return is;
    if (p.price < 0) { is.setstate(std::ios::failbit); return is; }
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.ageMonths)) return is;
    if (p.ageMonths < 0) { is.setstate(std::ios::failbit); return is; }
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.health)) return is;
    if (!(is >> sep) || sep != ';') { is.setstate(std::ios::failbit); return is; }
    if (!(is >> p.status)) return is;
    return is;
}

bool Plant::operator==(const Plant& other) const {
    return id == other.id;
}

bool Plant::operator<(const Plant& other) const {
    return ageMonths < other.ageMonths;
}

