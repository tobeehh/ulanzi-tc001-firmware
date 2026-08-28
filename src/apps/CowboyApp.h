#pragma once
#include "App.h"
#include "../providers/CowboyProvider.h"

// Akkustand des Cowboy-Rads. Der Provider ist unveraendert der aus dem
// e-Ink-Dashboard; neu ist nur, dass 37.888 Pixel auf 256 eindampfen: statt
// Karte, Adresse und Zeitstempel bleibt eine Zahl und ein Balken.
class CowboyApp : public App {
public:
    const char* name() const override { return "cowboy"; }
    uint32_t refreshIntervalMs() const override { return 5UL * 60UL * 1000UL; }
    bool fetch() override;
    void draw(uint32_t now) override;
    bool ready() const override { return live_.valid; }
    void onButton(Buttons::Id id, bool long_press) override;
    uint32_t accent() const override;
    String status() const override;

private:
    CowboySnapshot live_;
    uint8_t detail_ = 0;         // 0 = Ladung, 1 = Reichweite, 2 = Gesamt-km
};
