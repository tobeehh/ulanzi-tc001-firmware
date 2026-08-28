#pragma once
#include "App.h"
#include "../providers/PegelProvider.h"

// Elbpegel in Zentimetern ueber Pegelnullpunkt, mit Tendenz der letzten zwei
// Stunden. Bei Sturmflut faerbt sich alles - das ist der Fall, fuer den man
// so eine Anzeige ueberhaupt aufstellt.
class PegelApp : public App {
public:
    const char* name() const override { return "pegel"; }
    uint32_t refreshIntervalMs() const override { return 10UL * 60UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid && !live_.readings.empty(); }
    uint32_t accent() const override;
    String status() const override;
    void onButton(Buttons::Id id, bool long_press) override;

private:
    PegelSnapshot live_;
    uint8_t idx_ = 0;
};
