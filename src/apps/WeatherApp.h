#pragma once
#include "App.h"
#include "../providers/WeatherProvider.h"

class WeatherApp : public App {
public:
    const char* name() const override { return "weather"; }
    uint32_t refreshIntervalMs() const override { return 15UL * 60UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid; }
    void onButton(Buttons::Id id, bool long_press) override;
    uint32_t accent() const override;
    String status() const override;

private:
    void drawGlyph(uint8_t wmo, bool day, uint32_t now);
    WeatherSnapshot live_;
    uint8_t detail_ = 0;      // 0 = jetzt, 1 = heute max/min, 2 = morgen
};
