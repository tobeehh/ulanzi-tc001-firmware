#pragma once
#include "App.h"
#include "../providers/PollenProvider.h"

// Pollenflug fuer die eingestellte DWD-Teilregion. Gezeigt wird die Art mit
// der hoechsten Belastung; die Mitteltaste blaettert durch die uebrigen.
class PollenApp : public App {
public:
    const char* name() const override { return "pollen"; }
    uint32_t refreshIntervalMs() const override { return 6UL * 3600UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid && !live_.entries.empty(); }
    uint32_t accent() const override;
    String status() const override;
    void onButton(Buttons::Id id, bool long_press) override;

private:
    uint8_t pick() const;          // Index der gerade gezeigten Art
    PollenSnapshot live_;
    int8_t idx_ = -1;              // -1 = automatisch die staerkste
};
