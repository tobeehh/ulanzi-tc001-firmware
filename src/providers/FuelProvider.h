#pragma once
#include <Arduino.h>
#include <vector>

struct FuelStation {
    String name;
    String brand;
    String street;
    float price = 0.0f;
    float distance_km = 0.0f;
};

struct FuelSnapshot {
    bool valid = false;
    String fuel_type;          // "e5","e10","diesel"
    std::vector<FuelStation> stations;
    String last_update;
};

namespace FuelProvider {
bool fetchHamburg(FuelSnapshot& out);
}
