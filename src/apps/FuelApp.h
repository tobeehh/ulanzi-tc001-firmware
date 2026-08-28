#pragma once
#include "App.h"
#include "../providers/FuelProvider.h"

// Guenstigste Tankstelle in der Naehe. Der Preis ist die Aussage; welche
// Tankstelle es ist, wandert im Wechsel durch.
class FuelApp : public App {
public:
    const char* name() const override { return "sprit"; }
    uint32_t refreshIntervalMs() const override { return 20UL * 60UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid && !live_.stations.empty(); }
    uint32_t accent() const override;
    String status() const override;
    void onButton(Buttons::Id id, bool long_press) override;

private:
    FuelSnapshot live_;
    uint8_t idx_ = 0;
};
