#pragma once

#include <string>

class Variety {
private:
    int id;
    std::string name;
    std::string plantType;
    std::string color;
    int adaptationDays;
    std::string lightRequirement;
    std::string preferredLocation;
    double price;
    double heightM;
    std::string bloomPeriod;
    double crownDiameter;
    std::string growthForm;
public:
    Variety(int id, const std::string& name, const std::string& plantType,
            const std::string& color, int adaptationDays, const std::string& lightRequirement,
            const std::string& preferredLocation, double price = 0.0,
            double heightM = 0.0, const std::string& bloomPeriod = "",
            double crownDiameter = 0.0, const std::string& growthForm = "");

    void printInfo() const;
    bool matchesName(const std::string& query) const;
    bool fitsLocationType(const std::string& type) const;
    void writeTo(std::ostream& os) const;

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getPlantType() const { return plantType; }
    const std::string& getColor() const { return color; }
    int getAdaptationDays() const { return adaptationDays; }
    const std::string& getLightRequirement() const { return lightRequirement; }
    const std::string& getPreferredLocation() const { return preferredLocation; }
    double getPrice() const { return price; }
    double getHeightM() const { return heightM; }
    const std::string& getBloomPeriod() const { return bloomPeriod; }
    double getCrownDiameter() const { return crownDiameter; }
    const std::string& getGrowthForm() const { return growthForm; }
    void setName(const std::string& v) { name = v; }
    void setColor(const std::string& v) { color = v; }
    void setAdaptationDays(int v) { adaptationDays = v; }
    void setLightRequirement(const std::string& v) { lightRequirement = v; }
    void setPreferredLocation(const std::string& v) { preferredLocation = v; }
    void setPrice(double v) { price = v; }
    void setHeightM(double v) { heightM = v; }
    void setBloomPeriod(const std::string& v) { bloomPeriod = v; }
    void setCrownDiameter(double v) { crownDiameter = v; }
    void setGrowthForm(const std::string& v) { growthForm = v; }
};
