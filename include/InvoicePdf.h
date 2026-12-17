#pragma once

#include "Nursery.h"
#include <string>

class InvoicePdf {
public:
    static void createInvoice(const Nursery& nursery, int batchId, const std::string& filename);
};
