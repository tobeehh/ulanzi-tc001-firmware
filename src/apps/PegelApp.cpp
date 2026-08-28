#include "PegelApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

static uint32_t stateColor(PegelReading::State s) {
    switch (s) {
        case PegelReading::State::Erhoeht:         return 0xE0A000;
        case PegelReading::State::Sturmflut:       return 0xF04000;
        case PegelReading::State::SchwerSturmflut: return 0xFF0030;
        default:                                   return 0x2090D0;
    }
}

bool PegelApp::fetch() {
    PegelSnapshot s;
    if (!PegelProvider::fetchAll(s)) return false;
    AppManager::Lock l;
    live_ = s;
    if (idx_ >= live_.readings.size()) idx_ = 0;
    return true;
}

uint32_t PegelApp::accent() const {
    if (live_.readings.empty()) return 0x2090D0;
    return stateColor(live_.readings[idx_ % live_.readings.size()].state);
}

String PegelApp::status() const {
    if (live_.readings.empty()) return String();
    const auto& r = live_.readings[idx_ % live_.readings.size()];
    return r.station_name + ": " + String(r.cm) + " cm · " +
           (r.delta_2h >= 0 ? "+" : "") + String(r.delta_2h) + " cm/2h · " +
           PegelProvider::stateName(r.state) + " · " + r.last_ts;
}

void PegelApp::onButton(Buttons::Id id, bool long_press) {
    if (id != Buttons::Id::Mid || long_press) return;
    AppManager::Lock l;
    if (!live_.readings.empty()) idx_ = (uint8_t)((idx_ + 1) % live_.readings.size());
}

void PegelApp::draw(uint32_t now) {
    int16_t cm = 0, d2 = 0;
    PegelReading::State st = PegelReading::State::Unknown;
    {
        AppManager::Lock l;
        if (live_.readings.empty()) return;
        const auto& r = live_.readings[idx_ % live_.readings.size()];
        cm = r.cm; d2 = r.delta_2h; st = r.state;
    }
    const uint32_t col = stateColor(st);
    auto& g = Panel::gfx();

    // Links ein Wasserstand: gefuellt bis zur Hoehe des Pegels, mit einer
    // Welle obendrauf, die sich bewegt. Das ist der Teil, der von weitem sagt,
    // ob viel oder wenig Wasser drin ist.
    const int16_t lvl = (int16_t)constrain(map(cm, 100, 700, 1, 7), 1L, 7L);
    for (int16_t y = 8 - lvl; y < 8; y++)
        g.drawFastHLine(0, y, 8, Panel::rgb(Panel::dim(col, y == 8 - lvl ? 200 : 70)));
    const int16_t wob = (int16_t)((now / 260) % 8);
    g.drawPixel(wob, (int16_t)max(0, 8 - lvl - 1), Panel::rgb(Panel::dim(col, 150)));

    // Zahl mittig im Rest, dahinter die Tendenz als Pfeil aus zwei Pixeln.
    const int16_t X = 9, W = Board::WIDTH - X - 3;
    Panel::textCenteredIn(Panel::Font::Big, X, 0, W, 7, String(cm), col);
    const int16_t ax = Board::WIDTH - 2;
    const uint16_t ac = Panel::rgb(d2 == 0 ? 0x606060 : col);
    if (d2 > 0) { g.drawPixel(ax, 1, ac); g.drawPixel(ax - 1, 2, ac); g.drawPixel(ax + 1, 2, ac);
                  g.drawFastVLine(ax, 2, 4, ac); }
    else if (d2 < 0) { g.drawPixel(ax, 6, ac); g.drawPixel(ax - 1, 5, ac); g.drawPixel(ax + 1, 5, ac);
                  g.drawFastVLine(ax, 1, 4, ac); }
    else g.drawFastHLine(ax - 1, 4, 3, ac);
}
