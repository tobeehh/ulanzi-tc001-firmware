#include "CowboyApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

bool CowboyApp::fetch() {
    CowboySnapshot s;
    if (!CowboyProvider::fetchSnapshot(s)) return false;
    AppManager::Lock l;
    live_ = s;
    return true;
}

uint32_t CowboyApp::accent() const {
    const uint8_t soc = live_.state_of_charge;
    return soc >= 60 ? 0x00C853
         : soc >= 30 ? Panel::lerp(0xFFB000, 0x00C853, (uint8_t)((soc - 30) * 255 / 30))
                     : Panel::lerp(0xFF2000, 0xFFB000, (uint8_t)(soc * 255 / 30));
}

String CowboyApp::status() const {
    if (!live_.valid) return String();
    return String(live_.state_of_charge) + " % · " + String(live_.range_km) +
           " km · " + String(live_.total_km) + " km gesamt" +
           (live_.street.length() ? " · " + live_.street : "");
}

void CowboyApp::onButton(Buttons::Id id, bool long_press) {
    if (id == Buttons::Id::Mid && !long_press) detail_ = (detail_ + 1) % 3;
}

void CowboyApp::draw(uint32_t now) {
    uint8_t soc; uint16_t range; uint32_t total;
    {
        AppManager::Lock l;
        soc = live_.state_of_charge; range = live_.range_km; total = live_.total_km;
    }
    const uint32_t col = accent();

    // Der Ladestand ist die Flaeche: das ganze Panel ist die Batterie. Damit
    // ist der Wert schon aus dem Augenwinkel lesbar, und es bleibt nichts
    // dunkel liegen.
    const int16_t fw = (int16_t)(soc * Board::WIDTH / 100);
    Panel::gfx().fillRect(0, 0, fw, Board::HEIGHT, Panel::rgb(Panel::dim(col, 38)));
    if (fw < Board::WIDTH)
        Panel::gfx().fillRect(fw, 0, Board::WIDTH - fw, Board::HEIGHT,
                              Panel::rgb(Panel::dim(col, 7)));
    // Atmende Kante am Pegel - das einzige, was sich hier dauernd bewegt.
    if (fw > 0 && fw < Board::WIDTH) {
        const uint32_t p = now % 2600;
        const uint8_t  b = (uint8_t)(120 + ((p < 1300 ? p : 2600 - p) * 135) / 1300);
        Panel::gfx().drawFastVLine(fw - 1, 0, Board::HEIGHT, Panel::rgb(Panel::dim(col, b)));
    }

    String v;
    if (detail_ == 0)      v = String(soc) + "%";
    else if (detail_ == 1) v = String(range) + "km";
    else                   v = String(total) + "km";

    Panel::textCenteredIn(Panel::Font::Big, 0, 0, Board::WIDTH, Board::HEIGHT,
                          v, 0xFFFFFF);
}
