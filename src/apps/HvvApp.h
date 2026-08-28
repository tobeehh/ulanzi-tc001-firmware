#pragma once
#include "App.h"
#include "../providers/HvvProvider.h"

class HvvApp : public App {
public:
    const char* name() const override { return "hvv"; }
    uint32_t refreshIntervalMs() const override { return 60UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid && !live_.departures.empty(); }
    void onButton(Buttons::Id id, bool long_press) override;
    uint32_t accent() const override;
    String status() const override;
    void onShow() override { dep_ = 0; }

private:
    HvvSnapshot live_;
    uint8_t station_ = 0;    // Index in g_config.hvv.stations
    uint8_t dep_ = 0;        // welche Abfahrt gerade gezeigt wird
};
