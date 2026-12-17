#pragma once

#include "Plant.h"

class Flower : public Plant{
private:
    std::string bloomPeriod;
    std::string bloomColor;
public:
    void printInfo() const override;
    std::string careInstructions() const override;
    std::string getType() const override;
    void writeTo(std::ostream& os) const override;
    bool isSellable(const std::string& currentDate) const override;
    double requiredSpace() const override;
    bool needsAttention(const std::string& currentDate) const override;
    double effectivePrice(const std::string& currentDate) const override;

    Flower(int id, int vId, int bId, int lId, double pr, int aM,
        const std::string& hp, const std::string& stat,
        const std::string& bP, const std::string& bC);

    bool isBlooming(const std::string& currentDate) const;
    const std::string& getBloomPeriod() const { return bloomPeriod; }
    const std::string& getBloomColor() const { return bloomColor; }
};