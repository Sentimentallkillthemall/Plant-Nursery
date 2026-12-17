#include "Nursery.h"
#include "FileManager.h"
#include "InputUtils.h"
#include "exceptions/NurseryException.h"
#include "exceptions/IndexException.h"
#include "exceptions/EmptyException.h"
#include "exceptions/NotFoundException.h"
#include "exceptions/DuplicateException.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/InvalidInputException.h"
#include "exceptions/InvalidOperationException.h"

#include <iostream>
#include <string>

void printMenu() {
    std::cout << "\n=== Питомник растений ===\n"
              << "1. Добавить сорт\n"
              << "2. Добавить место\n"
              << "3. Добавить поставщика\n"
              << "4. Зарегистрировать партию\n"
              << "5. Просмотр растений\n"
              << "6. Просмотр партий\n"
              << "7. Просмотр заказов\n"
              << "8. Создать заказ\n"
              << "9. Продвинуть заказ\n"
              << "10. Отменить заказ\n"
              << "11. Списать растение\n"
              << "12. Карантин / снять с карантина\n"
              << "13. +N дней (календарь)\n"
              << "14. Отчёт по остаткам\n"
              << "15. Алерты\n"
              << "16. Сохранить state.txt\n"
              << "17. Загрузить state.txt\n"
              << "18. Создать report.txt\n"
              << "19. Удалить место\n"
              << "0. Выход\n"
              << "Выбор: ";
}

int main() {
    Nursery nursery;
    std::cout << "Текущая дата: " << nursery.getCurrentDate() << "\n";

    while (true) {
        printMenu();
        int choice;
        try {
            choice = readInt();
        } catch (const InvalidInputException& e) {
            std::cout << "Ошибка ввода: " << e.what() << "\n";
            continue;
        }
        if (choice == 0) break;

        try {
        switch (choice) {
        case 1: {
            std::string name, type, color, loc, light, bloomPeriod, growthForm;
            int adapt, lightChoice, typeChoice, bloomChoice, growthChoice;
            double heightM = 0.0, crownDiameter = 0.0;
            std::cout << "Название: "; std::cin >> name;
            std::cout << "Тип: 1-цветок 2-кустарник 3-дерево: ";
            typeChoice = readInt();
            if (typeChoice == 1) type = "цветок";
            else if (typeChoice == 2) type = "кустарник";
            else if (typeChoice == 3) type = "дерево";
            else throw InvalidDataException("Неверный тип растения");
            std::cout << "Цвет: "; std::cin >> color;
            std::cout << "Дней адаптации: "; adapt = readInt();
            std::cout << "Освещённость: 1-низкая 2-средняя 3-высокая: ";
            lightChoice = readInt();
            if (lightChoice == 1) light = "низкая";
            else if (lightChoice == 2) light = "средняя";
            else if (lightChoice == 3) light = "высокая";
            else throw InvalidDataException("Неверная освещённость");
            std::cout << "Предпочитаемое место: "; std::cin >> loc;
            double price;
            std::cout << "Цена (BYN): "; std::cin >> price;
            if (type == "дерево") {
                std::cout << "Высота дерева (м): "; std::cin >> heightM;
            } else if (type == "цветок") {
                std::cout << "Период цветения: 1-весна 2-лето 3-осень 4-зима: ";
                bloomChoice = readInt();
                if (bloomChoice == 1) bloomPeriod = "весна";
                else if (bloomChoice == 2) bloomPeriod = "лето";
                else if (bloomChoice == 3) bloomPeriod = "осень";
                else if (bloomChoice == 4) bloomPeriod = "зима";
                else throw InvalidDataException("Неверный период цветения");
            } else if (type == "кустарник") {
                std::cout << "Диаметр кроны (м): "; std::cin >> crownDiameter;
                std::cout << "Форма роста: 1-прямостоячий 2-ампельный 3-ползучий: ";
                growthChoice = readInt();
                if (growthChoice == 1) growthForm = "прямостоячий";
                else if (growthChoice == 2) growthForm = "ампельный";
                else if (growthChoice == 3) growthForm = "ползучий";
                else throw InvalidDataException("Неверная форма роста");
            }
            nursery.addVariety(name, type, color, adapt, light, loc, price,
                               heightM, bloomPeriod, crownDiameter, growthForm);
            break;
        }
        case 2: {
            std::string name, type, light;
            int cap, lightChoice;
            std::cout << "Название: "; std::cin >> name;
            std::cout << "Тип: "; std::cin >> type;
            std::cout << "Вместимость: "; cap = readInt();
            std::cout << "Освещённость: 1-низкая 2-средняя 3-высокая: ";
            lightChoice = readInt();
            if (lightChoice == 1) light = "низкая";
            else if (lightChoice == 2) light = "средняя";
            else if (lightChoice == 3) light = "высокая";
            else throw InvalidDataException("Неверная освещённость");
            double locQualityPct;
            std::cout << "Качество места (%): "; std::cin >> locQualityPct;
            nursery.addLocation(name, type, cap, light, locQualityPct / 100.0);
            break;
        }
        case 3: {
            std::string name, phone, email, spec, country;
            std::cout << "Название: "; std::cin >> name;
            std::cout << "Телефон: "; std::cin >> phone;
            std::cout << "Email: "; std::cin >> email;
            std::cout << "Специализация: "; std::cin >> spec;
            std::cout << "Страна: "; std::cin >> country;
            double qualityPct, priceFactor;
            std::cout << "Качество (%): "; std::cin >> qualityPct;
            std::cout << "Наценка (0.8-1.5): "; std::cin >> priceFactor;
            nursery.addSupplier(name, phone, email, spec, country, qualityPct / 100.0, priceFactor);
            break;
        }
        case 4: {
            int supId, varId, qty, locId;
            double cost;
            std::cout << "ID поставщика: "; supId = readInt();
            std::cout << "ID сорта: "; varId = readInt();
            std::cout << "Количество: "; qty = readInt();
            std::cout << "Стоимость: "; std::cin >> cost;
            std::cout << "ID места (-1 = авто): "; locId = readInt();
            nursery.registerArrival(supId, varId, qty, cost, locId);
            break;
        }
        case 5: {
            for (auto* p : nursery.getPlants()) {
                p->printInfo();
                std::cout << "\n---\n";
            }
            break;
        }
        case 6: {
            for (const auto& b : nursery.getBatches()) {
                b.printInfo();
                std::cout << "\n---\n";
            }
            break;
        }
        case 7: {
            for (const auto& o : nursery.getOrders()) {
                o.printInfo();
                std::cout << "\n---\n";
            }
            break;
        }
        case 8: {
            std::string name, phone;
            std::cout << "Имя клиента (обязательно): "; std::cin >> name;
            if (name.empty()) throw InvalidDataException("Имя клиента обязательно");
            std::cout << "Телефон (обязательно): "; std::cin >> phone;
            if (phone.empty()) throw InvalidDataException("Телефон клиента обязателен");
            std::cout << "ID растения: ";
            int pid = readInt();
            OrderItem item{pid, -1, 1, 0.0};
            int oid = nursery.createOrder(name, phone, {item});
            std::cout << "Заказ создан: " << oid << "\n";
            break;
        }
        case 9: {
            std::cout << "ID заказа: ";
            int oid = readInt();
            nursery.advanceOrder(oid);
            break;
        }
        case 10: {
            std::cout << "ID заказа: ";
            int oid = readInt();
            nursery.cancelOrder(oid);
            break;
        }
        case 11: {
            std::cout << "ID растения: ";
            int pid = readInt();
            nursery.writeOff(pid);
            break;
        }
        case 12: {
            std::cout << "ID растения: ";
            int pid = readInt();
            Plant* p = nursery.findPlant(pid);
            if (p) {
                if (p->getHealth() == "КАРАНТИН") p->releaseFromQuarantine();
                else p->quarantine();
            }
            break;
        }
        case 13: {
            std::cout << "Сколько дней: ";
            int n = readInt();
            nursery.advanceDays(n);
            std::cout << "Текущая дата: " << nursery.getCurrentDate() << "\n";
            break;
        }
        case 14: nursery.stockReport(); break;
        case 15: nursery.alerts(); break;
        case 16: FileManager::saveState(nursery, "state.txt"); FileManager::writeLog("Сохранено состояние"); break;
        case 17: FileManager::loadState(nursery, "state.txt"); FileManager::writeLog("Загружено состояние"); break;
        case 18: FileManager::createReport(nursery, "report.txt"); FileManager::writeLog("Создан отчёт"); break;
        case 19: {
            std::cout << "ID места: ";
            int lid = readInt();
            nursery.removeLocation(lid);
            std::cout << "Место удалено\n";
            break;
        }
        default:
            std::cout << "Неизвестный пункт\n";
            break;
        }
        } catch (const IndexException& e) {
            std::cout << "Ошибка индекса: " << e.what() << "\n";
        } catch (const EmptyException& e) {
            std::cout << "Пустая коллекция: " << e.what() << "\n";
        } catch (const NotFoundException& e) {
            std::cout << "Не найдено: " << e.what() << "\n";
        } catch (const DuplicateException& e) {
            std::cout << "Дубликат: " << e.what() << "\n";
        } catch (const InvalidDataException& e) {
            std::cout << "Некорректные данные: " << e.what() << "\n";
        } catch (const InvalidInputException& e) {
            std::cout << "Некорректный ввод: " << e.what() << "\n";
        } catch (const InvalidOperationException& e) {
            std::cout << "Недопустимая операция: " << e.what() << "\n";
        } catch (const NurseryException& e) {
            std::cout << "Ошибка питомника: " << e.what() << "\n";
        } catch (const std::exception& e) {
            std::cout << "Стандартная ошибка: " << e.what() << "\n";
        }
    }

    nursery.clearAll();
    return 0;
}
