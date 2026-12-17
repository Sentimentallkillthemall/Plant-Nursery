#pragma once

#include "Nursery.h"
#include <string>

class FileManager {
public:
    static void saveState(const Nursery& nursery, const std::string& filename);
    static void loadState(Nursery& nursery, const std::string& filename);
    static void writeLog(const std::string& message, const std::string& filename = "log.log");
    static void createReport(const Nursery& nursery, const std::string& filename = "report.txt");
};
