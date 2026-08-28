#include "WeatherApp.h"
#include "AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

bool WeatherApp::fetch() {
    WeatherSnapshot s;
    if (!WeatherProvider::fetchSnapshot(s)) return false;
    AppManager::Lock l;
    live_ = s;
    return true;
}

uint32_t WeatherApp::accent() const {
    const float t = live_.temperature_c;
    return t >= 25 ? 0xFF6000 : t >= 10 ? 0xFFC000 : t >= 0 ? 0x40C0FF : 0x80E0FF;
}

String WeatherApp::status() const {
    if (!live_.valid) return String();
    return String(live_.temperature_c, 1) + " °C · heute " +
           String((int)roundf(live_.min_today)) + "/" + String((int)roundf(live_.max_today)) +
           " · morgen " + String((int)roundf(live_.min_tomorrow)) + "/" +
           String((int)roundf(live_.max_tomorrow)) + " · " +
           WeatherProvider::describeCode(live_.weather_code);
}

void WeatherApp::onButton(Buttons::Id id, bool long_press) {
    if (id == Buttons::Id::Mid && !long_press) detail_ = (detail_ + 1) % 3;
}

// 8x8-Piktogramm aus Primitiven, ueber die volle Hoehe. Auf dem e-Ink lagen
// dafuer PNG-Bitmaps in Pictograms.h - bei 8x8 ist Zeichnen kuerzer als jedes
// Bitmap, kostet kein Flash und kann nicht "Icon fehlt" werden.
void WeatherApp::drawGlyph(uint8_t wmo, bool day, uint32_t now) {
    auto& g = Panel::gfx();
    const uint32_t sun   = day ? 0xFFB000 : 0x90A0D0;
    const uint32_t cloud = 0x8894A4;
    const uint32_t rain  = 0x2090FF;
    const uint32_t snow  = 0xC8E8FF;
    const uint32_t bolt  = 0xFFE000;

    const bool clear_sky = wmo <= 1;
    const bool partly    = wmo == 2;
    const bool wet       = (wmo >= 51 && wmo <= 67) || (wmo >= 80 && wmo <= 82);
    const bool snowfall  = wmo >= 71 && wmo <= 77;
    const bool thunder   = wmo >= 95;
    const bool has_cloud = !clear_sky;

    if (clear_sky || partly) {
        // Sonne oben links, bei "teils bewoelkt" weiter nach oben gerueckt
        const int16_t cy = partly ? 2 : 3;
        g.fillCircle(3, cy, 2, Panel::rgb(sun));
        if (clear_sky) {
            // Strahlen pulsieren langsam, damit klare Sicht nicht tot wirkt
            const uint32_t p = now % 3000;
            const uint8_t  b = (uint8_t)(90 + ((p < 1500 ? p : 3000 - p) * 165) / 1500);
            const uint16_t c = Panel::rgb(Panel::dim(sun, b));
            g.drawPixel(3, 0, c); g.drawPixel(3, 6, c);
            g.drawPixel(0, 3, c); g.drawPixel(6, 3, c);
            g.drawPixel(0, 0, c); g.drawPixel(6, 6, c);
        }
    }
    if (has_cloud) {
        g.fillRoundRect(0, 3, 8, 3, 1, Panel::rgb(cloud));
        g.fillCircle(5, 3, 1, Panel::rgb(cloud));
    }
    // Niederschlag faellt; die Phase kommt aus der Uhr, nicht aus einem Zaehler
    if (wet || snowfall) {
        const uint32_t c = Panel::rgb(snowfall ? snow : rain);
        for (uint8_t i = 0; i < 4; i++) {
            const int16_t y = (int16_t)(6 + ((now / 200 + i) % 2));
            g.drawPixel((int16_t)(i * 2), y, c);
        }
    }
    if (thunder) {
        const bool flash = (now / 900) % 5 == 0;
        const uint16_t c = Panel::rgb(flash ? 0xFFFFFF : bolt);
        g.drawPixel(4, 6, c); g.drawPixel(3, 7, c); g.drawPixel(4, 7, c);
    }
}

void WeatherApp::draw(uint32_t now) {
    float t_now, tmax, tmin, tmax_tom, tmin_tom;
    uint8_t code, code_tom;
    bool day;
    {
        AppManager::Lock l;
        t_now = live_.temperature_c; tmax = live_.max_today; tmin = live_.min_today;
        tmax_tom = live_.max_tomorrow; tmin_tom = live_.min_tomorrow;
        code = live_.weather_code; code_tom = live_.code_tomorrow; day = live_.is_day;
    }

    const int16_t X = 9;                       // rechts vom Piktogramm
    const int16_t W = Board::WIDTH - X;
    const uint32_t col = accent();

    int lo, hi, val;
    String v;
    if (detail_ == 0) {
        val = (int)roundf(t_now); lo = (int)roundf(tmin); hi = (int)roundf(tmax);
        v = String(val);
    } else if (detail_ == 1) {
        lo = (int)roundf(tmin); hi = (int)roundf(tmax); val = hi;
        v = String(lo) + "/" + String(hi);
    } else {
        lo = (int)roundf(tmin_tom); hi = (int)roundf(tmax_tom); val = hi;
        v = String(lo) + "/" + String(hi);
    }

    // Unterste Zeile: die Spanne des Tages von kalt nach warm, mit einer Marke
    // dort, wo der aktuelle Wert liegt. Kostet eine Zeile und sagt mehr als
    // eine zweite Zahl, fuer die ohnehin kein Platz waere.
    if (hi > lo) {
        for (int16_t x = X; x < Board::WIDTH; x++) {
            const uint8_t t = (uint8_t)((x - X) * 255 / (W - 1));
            Panel::gfx().drawPixel(x, 7, Panel::rgb(Panel::dim(
                Panel::lerp(0x0060C0, 0xFF5000, t), 70)));
        }
        const int16_t mx = X + constrain((val - lo) * (W - 1) / (hi - lo), 0, W - 1);
        Panel::gfx().drawPixel(mx, 7, Panel::rgb(0xFFFFFF));
    }

    if (detail_ == 0) {
        // Zahl und Gradring zusammen mittig setzen, nicht die Zahl allein
        const uint16_t tw = Panel::textWidth(Panel::Font::Big, v);
        const int16_t  x  = (int16_t)(X + (W - (tw + 3)) / 2);
        Panel::text(Panel::Font::Big, x, 0, v, col);
        Panel::gfx().drawRect((int16_t)(x + tw + 1), 0, 2, 2, Panel::rgb(col));
    } else {
        Panel::textCenteredIn(Panel::Font::Small, X, 0, W, 7, v, col);
    }

    drawGlyph(detail_ == 2 ? code_tom : code, day, now);
}
