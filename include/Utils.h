#pragma once

#include <string>

// Текущая дата ПК в формате "YYYY-MM-DD"
std::string todayDate();

// Дата + n дней (n может быть отрицательным), формат "YYYY-MM-DD"
std::string addDays(const std::string& date, int n);

// true, если a < b (строковое сравнение корректно для "YYYY-MM-DD")
bool dateBefore(const std::string& a, const std::string& b);

// Разница в днях: to - from (может быть отрицательной)
int daysBetween(const std::string& from, const std::string& to);

// Международный телефон: +код страны (1-3 цифры, первая не 0), далее 1-5 групп по 1-4 цифры через дефис или пробел
bool isValidPhone(const std::string& phone);
