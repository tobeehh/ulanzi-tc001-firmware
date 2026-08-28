#pragma once
#include "App.h"
#include "../providers/WasteProvider.h"

// Naechste Abfuhr der Stadtreinigung. Auf dem e-Ink stand hier eine Liste mit
// fuenf Terminen - hier bleibt die naechste Tonne und wie lange es noch dauert.
class WasteApp : public App {
public:
    const char* name() const override { return "muell"; }
    uint32_t refreshIntervalMs() const override { return 6UL * 3600UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid && !live_.pickups.empty(); }
    uint32_t accent() const override;
    String status() const override;
    void onButton(Buttons::Id id, bool long_press) override;

private:
    WasteSnapshot live_;
    uint8_t idx_ = 0;      // welcher Termin gezeigt wird
};
