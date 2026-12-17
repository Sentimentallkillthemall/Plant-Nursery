#pragma once

#include "Plant.h"

class Tree : public Plant{
private:
    double heightM;
    std::string lightRequirement;
public:
    void printInfo() const override;
    std::string careInstructions() const override;
    std::string getType() const override;
    void writeTo(std::ostream& os) const override;
    bool isSellable(const std::string& currentDate) const override;
    double requiredSpace() const override;
    bool needsAttention(const std::string& currentDate) const override;

    Tree(int id, int vId, int bId, int lId, double pr, int aM,
    const std::string& hp, const std::string& stat,
    double h, const std::string& light);

    double getHeightM() const { return heightM; }
    const std::string& getLightRequirement() const { return lightRequirement; }
};