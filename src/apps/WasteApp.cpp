#include "WasteApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

// Die Farben der Hamburger Tonnen. Schwarz laesst sich nicht leuchten, also
// bekommt der Restmuell ein helles Grau.
static uint32_t kindColor(WasteKind k) {
    switch (k) {
        case WasteKind::Bio:       return 0x30B040;
        case WasteKind::Wertstoff: return 0xE0B000;
        case WasteKind::Papier:    return 0x2878D0;
        case WasteKind::Restmuell: return 0xA0A6B0;
        default:                   return 0x707880;
    }
}
static const char* kindName(WasteKind k) {
    switch (k) {
        case WasteKind::Bio:       return "Bio";
        case WasteKind::Wertstoff: return "Wertstoff";
        case WasteKind::Papier:    return "Papier";
        case WasteKind::Restmuell: return "Restmuell";
        default:                   return "Abfuhr";
    }
}

bool WasteApp::fetch() {
    WasteSnapshot s;
    if (!WasteProvider::fetchHamburg(s)) return false;
    AppManager::Lock l;
    live_ = s;
    if (idx_ >= live_.pickups.size()) idx_ = 0;
    return true;
}

uint32_t WasteApp::accent() const {
    if (live_.pickups.empty()) return 0x707880;
    return kindColor(live_.pickups[idx_ % live_.pickups.size()].kind);
}

String WasteApp::status() const {
    if (live_.pickups.empty()) return String();
    const auto& p = live_.pickups[idx_ % live_.pickups.size()];
    return String(kindName(p.kind)) + " · " + p.date_str + " · " +
           (p.days_until == 0 ? String("heute")
                              : String("in ") + String(p.days_until) + " Tagen");
}

void WasteApp::onButton(Buttons::Id id, bool long_press) {
    if (id != Buttons::Id::Mid || long_press) return;
    AppManager::Lock l;
    if (!live_.pickups.empty()) idx_ = (uint8_t)((idx_ + 1) % live_.pickups.size());
}

void WasteApp::draw(uint32_t now) {
    WasteKind kind = WasteKind::Unknown;
    int16_t days = 0;
    uint8_t total = 0;
    WasteKind others[6] = {};
    {
        AppManager::Lock l;
        total = (uint8_t)min<size_t>(live_.pickups.size(), 6);
        if (!total) return;
        const auto& p = live_.pickups[idx_ % live_.pickups.size()];
        kind = p.kind; days = p.days_until;
        for (uint8_t i = 0; i < total; i++) others[i] = live_.pickups[i].kind;
    }
    const uint32_t col = kindColor(kind);

    // Tonne aus Primitiven: Deckel, Korpus, zwei Raeder. Auf 8x8 reicht das,
    // um sie als Tonne zu erkennen - und die Farbe sagt, welche es ist.
    auto& g = Panel::gfx();
    g.fillRect(1, 0, 6, 1, Panel::rgb(Panel::dim(col, 150)));   // Deckel
    g.fillRect(1, 2, 6, 4, Panel::rgb(col));                    // Korpus
    g.drawPixel(1, 6, Panel::rgb(Panel::dim(col, 90)));
    g.drawPixel(6, 6, Panel::rgb(Panel::dim(col, 90)));

    // Ist es heute oder morgen so weit, zaehlt das Wort mehr als die Zahl.
    const int16_t X = 9, W = Board::WIDTH - X;
    if (days <= 0) {
        // Heute: der Korpus pulsiert, damit es auffaellt
        const uint32_t p = now % 1600;
        const uint8_t  b = (uint8_t)(120 + ((p < 800 ? p : 1600 - p) * 135) / 800);
        g.fillRect(1, 2, 6, 4, Panel::rgb(Panel::dim(col, b)));
        Panel::textCenteredIn(Panel::Font::Small, X, 0, W, 7, "heute", col);
    } else if (days == 1) {
        Panel::textCenteredIn(Panel::Font::Small, X, 0, W, 7, "morgen", col);
    } else {
        Panel::textCenteredIn(Panel::Font::Big, X, 0, W, 7, String(days) + "d", col);
    }

    // Unterste Zeile: die naechsten Termine als Farbpunkte, der gezeigte hell.
    for (uint8_t i = 0; i < total; i++) {
        const int16_t x = (int16_t)(X + 1 + i * 4);
        if (x >= Board::WIDTH) break;
        const uint32_t c = kindColor(others[i]);
        g.drawFastHLine(x, 7, 3, Panel::rgb(i == idx_ ? c : Panel::dim(c, 45)));
    }
}
