#include "Utils.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <regex>

namespace {

bool isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int daysInMonth(int y, int m) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeapYear(y)) return 29;
    return days[m - 1];
}

} // namespace

std::string todayDate() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &t);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    return std::string(buf);
}

std::string addDays(const std::string& date, int n) {
    int y = std::stoi(date.substr(0, 4));
    int m = std::stoi(date.substr(5, 2));
    int d = std::stoi(date.substr(8, 2));

    while (n > 0) {
        ++d;
        if (d > daysInMonth(y, m)) {
            d = 1;
            ++m;
            if (m > 12) { m = 1; ++y; }
        }
        --n;
    }
    while (n < 0) {
        --d;
        if (d < 1) {
            --m;
            if (m < 1) { m = 12; --y; }
            d = daysInMonth(y, m);
        }
        ++n;
    }

    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    return std::string(buf);
}

bool dateBefore(const std::string& a, const std::string& b) {
    return a < b;
}

int daysBetween(const std::string& from, const std::string& to) {
    if (from.size() < 10 || to.size() < 10) return 0;
    auto toDays = [](const std::string& d) {
        int y = std::stoi(d.substr(0, 4));
        int m = std::stoi(d.substr(5, 2));
        int day = std::stoi(d.substr(8, 2));
        static const int cum[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
        int days = y * 365 + y / 4 - y / 100 + y / 400 + cum[m - 1] + day;
        if (isLeapYear(y) && m > 2) ++days;
        return days;
    };
    return toDays(to) - toDays(from);
}

bool isValidPhone(const std::string& phone) {
    static const std::regex re(R"(^\+[1-9]\d{0,2}([ -]\d{1,4}){1,5}$)");
    return std::regex_match(phone, re);
}
