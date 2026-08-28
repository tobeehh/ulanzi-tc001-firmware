#include "FuelApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

bool FuelApp::fetch() {
    FuelSnapshot s;
    if (!FuelProvider::fetchHamburg(s)) return false;
    AppManager::Lock l;
    live_ = s;
    if (idx_ >= live_.stations.size()) idx_ = 0;
    return true;
}

// Gruen fuer die guenstigste, rot fuer die teuerste der gefundenen - ein
// absoluter Schwellwert waere bei Spritpreisen in einem Jahr falsch.
uint32_t FuelApp::accent() const {
    if (live_.stations.empty()) return 0xFFFFFF;
    float lo = live_.stations[0].price, hi = lo;
    for (const auto& s : live_.stations) { lo = min(lo, s.price); hi = max(hi, s.price); }
    const float p = live_.stations[idx_ % live_.stations.size()].price;
    if (hi - lo < 0.005f) return 0x30B040;
    const uint8_t t = (uint8_t)(constrain((p - lo) / (hi - lo), 0.0f, 1.0f) * 255);
    return Panel::lerp(0x30B040, 0xE03000, t);
}

String FuelApp::status() const {
    if (live_.stations.empty()) return String();
    const auto& s = live_.stations[idx_ % live_.stations.size()];
    return live_.fuel_type + " " + String(s.price, 3) + " · " + s.brand + " · " +
           String(s.distance_km, 1) + " km · " + s.street;
}

void FuelApp::onButton(Buttons::Id id, bool long_press) {
    if (id != Buttons::Id::Mid || long_press) return;
    AppManager::Lock l;
    if (!live_.stations.empty()) idx_ = (uint8_t)((idx_ + 1) % live_.stations.size());
}

void FuelApp::draw(uint32_t now) {
    float price = 0, dist = 0;
    String brand;
    uint8_t total = 0;
    {
        AppManager::Lock l;
        total = (uint8_t)live_.stations.size();
        if (!total) return;
        const auto& s = live_.stations[idx_ % total];
        price = s.price; dist = s.distance_km; brand = s.brand;
    }
    const uint32_t col = accent();

    // Deutscher Spritpreis: drei Nachkommastellen, die letzte kleiner gesetzt -
    // so steht es auch an der Zapfsaeule.
    char head[8], tail[3];
    snprintf(head, sizeof(head), "%.2f", price);
    snprintf(tail, sizeof(tail), "%d", (int)roundf(price * 1000) % 10);

    if ((now / 3600) % 2 == 0) {
        const uint16_t wh = Panel::textWidth(Panel::Font::Big, head);
        const uint16_t wt = Panel::textWidth(Panel::Font::Small, tail);
        const int16_t  x0 = (int16_t)((Board::WIDTH - (wh + 1 + wt)) / 2);
        Panel::text(Panel::Font::Big, x0, 0, head, col);
        Panel::text(Panel::Font::Small, (int16_t)(x0 + wh + 1), 3, tail, Panel::dim(col, 190));
    } else {
        Panel::textScroll(Panel::Font::Small, 0, 5, Board::WIDTH,
                          brand + " " + String(dist, 1) + " km", 0xB0B0B0, now);
    }

    // Unterste Zeile: wo dieser Preis im Feld der gefundenen Tankstellen liegt.
    for (uint8_t i = 0; i < total && i < 8; i++) {
        const int16_t x = (int16_t)(2 + i * 4);
        Panel::gfx().drawFastHLine(x, 7, 3,
            Panel::rgb(i == idx_ ? col : Panel::dim(col, 40)));
    }
}
