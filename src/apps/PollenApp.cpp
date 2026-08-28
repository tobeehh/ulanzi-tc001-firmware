#include "PollenApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

// 0..6 von unauffaellig nach kraeftig.
static uint32_t levelColor(uint8_t lv) {
    static const uint32_t C[7] = {0x2A6E3A, 0x60A020, 0xA0C020,
                                  0xE0C000, 0xE08000, 0xE84000, 0xFF0030};
    return C[lv > 6 ? 6 : lv];
}

bool PollenApp::fetch() {
    PollenSnapshot s;
    if (!PollenProvider::fetch(s)) return false;
    AppManager::Lock l;
    live_ = s;
    if (idx_ >= (int8_t)live_.entries.size()) idx_ = -1;
    return true;
}

uint8_t PollenApp::pick() const {
    if (live_.entries.empty()) return 0;
    if (idx_ >= 0) return (uint8_t)idx_;
    uint8_t best = 0;
    for (uint8_t i = 1; i < live_.entries.size(); i++)
        if (live_.entries[i].today_level > live_.entries[best].today_level) best = i;
    return best;
}

uint32_t PollenApp::accent() const {
    if (live_.entries.empty()) return 0x2A6E3A;
    return levelColor(live_.entries[pick()].today_level);
}

String PollenApp::status() const {
    if (live_.entries.empty()) return String();
    const auto& e = live_.entries[pick()];
    return live_.region_name + ": " + e.name + " " +
           PollenProvider::describe(e.today_level) + " · morgen " +
           PollenProvider::describe(e.tomorrow_level);
}

void PollenApp::onButton(Buttons::Id id, bool long_press) {
    if (id != Buttons::Id::Mid || long_press) return;
    AppManager::Lock l;
    if (live_.entries.empty()) return;
    // Nach der letzten Art zurueck auf "automatisch die staerkste".
    idx_ = (idx_ + 1 >= (int8_t)live_.entries.size()) ? -1 : (int8_t)(idx_ + 1);
}

void PollenApp::draw(uint32_t now) {
    String nm;
    uint8_t lv = 0, tom = 0;
    bool automatic = false;
    {
        AppManager::Lock l;
        if (live_.entries.empty()) return;
        const auto& e = live_.entries[pick()];
        nm = e.name; lv = e.today_level; tom = e.tomorrow_level;
        automatic = idx_ < 0;
    }
    const uint32_t col = levelColor(lv);

    // Name laeuft durch, solange er nicht passt - deshalb zuerst gezeichnet.
    Panel::textScroll(Panel::Font::Small, 0, 5, Board::WIDTH, nm, col, now);

    // Unterste Zeile: die Skala 0..6 als sieben Bloecke, bis zum heutigen Wert
    // ausgefuellt. Der Block fuer morgen blinkt, wenn es schlimmer wird.
    for (uint8_t i = 0; i < 7; i++) {
        const int16_t x = (int16_t)(2 + i * 4);
        const bool on = i <= lv;
        Panel::gfx().drawFastHLine(x, 7, 3,
            Panel::rgb(on ? levelColor(i) : 0x141821));
    }
    if (tom > lv && (now / 500) % 2 == 0) {
        const int16_t x = (int16_t)(2 + (tom > 6 ? 6 : tom) * 4);
        Panel::gfx().drawFastHLine(x, 7, 3, Panel::rgb(levelColor(tom)));
    }
    // Punkt oben rechts, solange automatisch die staerkste Art gezeigt wird.
    if (automatic) Panel::gfx().drawPixel(31, 0, Panel::rgb(Panel::dim(col, 90)));
}
