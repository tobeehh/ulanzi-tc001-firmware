#include "HvvApp.h"
#include "AppManager.h"
#include "../config/Config.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

// Linienfarben nach HVV-Konvention, so weit 32x8 das hergibt.
static uint32_t lineColor(char type) {
    // Der Provider bildet alles Unbekannte auf 'B' ab, deshalb braucht auch
    // der Bus eine eigene Farbe - sonst sieht jede zweite Abfahrt grau aus.
    switch (type) {
        case 'S': return 0x00A040;   // S-Bahn
        case 'U': return 0x0060E0;   // U-Bahn
        case 'M': return 0xE04000;   // MetroBus
        case 'B': return 0xA03818;   // Bus
        case 'F': return 0x0090A0;   // Faehre
        case 'R':
        case 'I': return 0xC00030;   // Regional / Fernverkehr
        default:  return 0x808080;
    }
}

bool HvvApp::fetch() {
    if (g_config.hvv.stations.empty()) return false;
    const auto& st = g_config.hvv.stations[station_ % g_config.hvv.stations.size()];
    HvvSnapshot s;
    if (!HvvProvider::fetchDepartures(st.station_id, st.max_departures, st.display_name, s))
        return false;
    AppManager::Lock l;
    live_ = s;
    if (dep_ >= live_.departures.size()) dep_ = 0;
    return true;
}

uint32_t HvvApp::accent() const {
    if (live_.departures.empty()) return 0x808080;
    const auto& d = live_.departures[dep_ % live_.departures.size()];
    return lineColor(d.type.length() ? d.type[0] : '?');
}

void HvvApp::onButton(Buttons::Id id, bool long_press) {
    if (id != Buttons::Id::Mid) return;
    if (long_press) {
        // Lang = naechste Station. Der Fetch laeuft im Datentask nach.
        if (!g_config.hvv.stations.empty())
            station_ = (uint8_t)((station_ + 1) % g_config.hvv.stations.size());
        dep_ = 0;
        AppManager::requestRefresh();
    } else {
        AppManager::Lock l;
        if (!live_.departures.empty())
            dep_ = (uint8_t)((dep_ + 1) % live_.departures.size());
    }
}

String HvvApp::status() const {
    if (live_.departures.empty()) return live_.station_name;
    const auto& d = live_.departures[dep_ % live_.departures.size()];
    return live_.station_name + ": " + d.line + " " + d.destination + " · " +
           (d.minutes < 0 ? String("ab") : String(d.minutes) + " min") +
           (d.delay_min > 0 ? " (+" + String(d.delay_min) + ")" : "");
}

void HvvApp::draw(uint32_t now) {
    String line, dest, hhmm;
    int16_t mins = 0, delay = 0;
    uint8_t total = 0;
    char type = '?';
    {
        AppManager::Lock l;
        total = (uint8_t)live_.departures.size();
        if (total) {
            const auto& d = live_.departures[dep_ % total];
            line = d.line; dest = d.destination; hhmm = d.time_hhmm;
            mins = d.minutes; delay = d.delay_min;
            type = d.type.length() ? d.type[0] : '?';
        }
    }
    if (!total) {
        Panel::textCenteredIn(Panel::Font::Small, 0, 0, Board::WIDTH, Board::HEIGHT,
                              "--", 0x404040);
        return;
    }

    // Das Badge waechst mit der Liniennummer statt fest 12 Spalten breit zu
    // sein. Nur so geht die Nummer exakt mittig auf: bei fester Breite bleibt
    // je nach Textbreite ein ungerader Rest, der sich nicht teilen laesst.
    // Zwei Pixel Luft links und rechts, Hoehe 7 - bei 5 Pixeln Glyphenhoehe
    // also je eine Zeile oben und unten.
    constexpr int16_t BH = 7;
    const uint16_t lw = Panel::textWidth(Panel::Font::Small, line);
    const int16_t BW = constrain((int16_t)lw + 4, (int16_t)7, (int16_t)16);
    const int16_t X = BW + 1, W = Board::WIDTH - X;
    const uint32_t lc = lineColor(type);

    // Rechte Seite zuerst: textScroll() maskiert die volle Hoehe und wuerde
    // das Badge sonst wieder ausradieren.
    const bool show_time = (now / 3400) % 2 == 0;
    if (show_time) {
        // Verspaetung faerbt die Zahl, ohne Platz fuer ein Wort zu brauchen.
        const uint32_t c = delay >= 5 ? 0xFF3000 : delay >= 1 ? 0xFFB000 : 0xFFFFFF;
        if (mins >= 0 && mins < 60) {
            Panel::textCenteredIn(Panel::Font::Big, X, 0, W, 7, String(mins), c);
        } else {
            Panel::textCenteredIn(Panel::Font::Small, X, 0, W, 7,
                                  mins < 0 ? String("ab") : hhmm, c);
        }
    } else {
        Panel::textScroll(Panel::Font::Small, X, 5, W, dest, 0xB0B0B0, now);
    }

    // Badge ueber die volle Hoehe, Liniennummer exakt mittig - waagerecht und
    // senkrecht an den leuchtenden Pixeln gemessen, nicht am Textcursor.
    Panel::gfx().fillRect(0, 0, BW, BH, Panel::rgb(Panel::dim(lc, 170)));
    Panel::textCenteredIn(Panel::Font::Small, 0, 0, BW, BH, line, 0xFFFFFF);

    // Unterste Zeile rechts: welche der Abfahrten gerade dransteht.
    if (total > 1) {
        const int16_t step = W / total;
        for (uint8_t i = 0; i < total; i++) {
            const int16_t x = X + (int16_t)i * step + (step - 1) / 2;
            if (x >= Board::WIDTH) break;
            Panel::gfx().drawPixel(x, 7, Panel::rgb(i == dep_ ? lc : 0x181818));
        }
    }
}
