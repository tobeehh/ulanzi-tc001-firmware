#pragma once
#include "App.h"

// Uhrzeit und Datum. Die einzige App ohne Datenquelle - die Zeit kommt per
// NTP aus dem WifiManager, der die Zeitzone dort schon setzt.
class ClockApp : public App {
public:
    const char* name() const override { return "clock"; }
    uint32_t refreshIntervalMs() const override { return 3600UL * 1000UL; }
    bool fetch() override { return true; }          // nichts zu holen
    void draw(uint32_t now) override;
    bool ready() const override;
    uint32_t accent() const override;
    String status() const override;
    void onButton(Buttons::Id id, bool long_press) override;

private:
    uint8_t detail_ = 0;    // 0 = Uhr, 1 = Datum, 2 = Wochentag ausgeschrieben
};
