#pragma once

#include "Plant.h"

class Shrub : public Plant{
private:
    double crownDiameter;
    std::string growthForm;
public:
    void printInfo() const override;
    std::string careInstructions() const override;
    std::string getType() const override;
    void writeTo(std::ostream& os) const override;
    bool isSellable(const std::string& currentDate) const override;
    double requiredSpace() const override;
    bool needsAttention(const std::string& currentDate) const override;

    Shrub(int id, int vId, int bId, int lId, double pr, int aM,
    const std::string &hp, const std::string &stat,
    double cD, const std::string& form);

    bool needsPruning() const;
    double getCrownDiameter() const { return crownDiameter; }
    const std::string& getGrowthForm() const { return growthForm; }
};