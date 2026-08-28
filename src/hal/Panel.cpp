#include "Panel.h"
#include "Board.h"
#include "../config/Config.h"
#include "Sensors.h"
#include <Fonts/TomThumb.h>

namespace Panel {

static CRGB s_leds[Board::WIDTH * Board::HEIGHT];
static Font s_font = Font::Big;

// Adafruit_GFX reicht Farben als 16-Bit-Wert durch. Statt sie dorthin zu
// quetschen, dient dieser Wert als Index in eine Palette echter 24-Bit-Farben,
// die pro Bild neu gefuellt wird. Ein einzelnes "aktuelle Farbe"-Register
// waere zu wenig: Aufrufer legen sich mehrere Farben vorab in Variablen, und
// dann muss jede davon ihren eigenen Platz behalten.
static uint32_t s_pal[64];
static uint8_t  s_pal_n = 0;
static int16_t  s_dx = 0, s_dy = 0;
static uint8_t  s_bri = 40;

// Adafruit_GFX kennt nur 16-Bit-565-Farben, und Adafruit_NeoMatrix jagte die
// zusaetzlich durch eine Gammatabelle - Ergebnis waren sichtbar falsche Toene.
// Hier dient der Farbwert nur noch als Ein/Aus-Marke; gezeichnet wird mit
// s_ink, das Panel::rgb() unmittelbar vorher setzt.
class Canvas : public Adafruit_GFX {
public:
    Canvas() : Adafruit_GFX(Board::WIDTH, Board::HEIGHT) {}
    void drawPixel(int16_t x, int16_t y, uint16_t c) override {
        x += s_dx; y += s_dy;
        if (x < 0 || y < 0 || x >= Board::WIDTH || y >= Board::HEIGHT) return;
        // topLeft + rows + serpentine, wie die Matrix im TC001 verdrahtet ist
        const uint16_t idx = y * Board::WIDTH + ((y & 1) ? (Board::WIDTH - 1 - x) : x);
        if (!c || c > 64) { s_leds[idx] = CRGB::Black; return; }
        const uint32_t hex = s_pal[c - 1];
        s_leds[idx] = CRGB((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF);
    }
};

static Canvas s_g;

Adafruit_GFX& gfx() { return s_g; }

void begin() {
    pinMode(Board::PIN_BUZZER, INPUT_PULLDOWN);   // sonst pfeift der Summer
    analogSetPinAttenuation(Board::PIN_LDR, ADC_11db);
    FastLED.addLeds<WS2812B, Board::PIN_MATRIX, GRB>(s_leds, Board::WIDTH * Board::HEIGHT);
    // Temporales Dithering flimmert, sobald show() nicht in exakt gleichen
    // Abstaenden kommt - und das tut es hier nie, weil Netzwerk dazwischenfunkt.
    FastLED.setDither(0);
    FastLED.setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(g_config.brightness);
    FastLED.clear(true);
    s_g.setTextWrap(false);
}

void clear() {
    s_pal_n = 0;                  // Palette gilt genau ein Bild lang
    s_g.fillScreen(0);
}
void show()  { FastLED.show(); }

uint16_t rgb(uint32_t hex) {
    if (!hex) return 0;                                   // 0 bleibt Schwarz
    for (uint8_t i = 0; i < s_pal_n; i++)
        if (s_pal[i] == hex) return i + 1;                // schon vergeben
    if (s_pal_n < 64) { s_pal[s_pal_n] = hex; return ++s_pal_n; }
    s_pal[63] = hex;                                      // Notnagel bei Ueberlauf
    return 64;
}

uint32_t dim(uint32_t hex, uint8_t f) {
    uint32_t r = ((hex >> 16) & 0xFF) * f / 255;
    uint32_t g = ((hex >> 8)  & 0xFF) * f / 255;
    uint32_t b = ( hex        & 0xFF) * f / 255;
    return (r << 16) | (g << 8) | b;
}

uint32_t lerp(uint32_t a, uint32_t b, uint8_t t) {
    int32_t ar = (a >> 16) & 0xFF, ag = (a >> 8) & 0xFF, ab = a & 0xFF;
    int32_t br = (b >> 16) & 0xFF, bg = (b >> 8) & 0xFF, bb = b & 0xFF;
    return ((uint32_t)(ar + (br - ar) * t / 255) << 16)
         | ((uint32_t)(ag + (bg - ag) * t / 255) << 8)
         |  (uint32_t)(ab + (bb - ab) * t / 255);
}

// Weder die 5x7-Standardschrift noch TomThumb haben Glyphen jenseits von
// ASCII - eine Umlautpunktreihe braucht Zeilen, die auf 8 Pixeln Hoehe nicht
// da sind. Statt Kaestchen anzuzeigen wird umgeschrieben: "Muell", "Graeser",
// "Strasse". Das Ziel ist ein fester Puffer, damit draw() nichts anfordert.
static const char* ascii(const String& in) {
    static char buf[128];
    const char* p = in.c_str();
    size_t o = 0;
    while (*p && o + 3 < sizeof(buf)) {
        const uint8_t c = (uint8_t)*p;
        if (c < 0x80) { buf[o++] = *p++; continue; }
        if (!p[1]) break;                       // abgeschnittene Sequenz
        const uint8_t c2 = (uint8_t)p[1];
        const char* rep = nullptr;
        if (c == 0xC3) {
            switch (c2) {
                case 0xA4: rep = "ae"; break;   case 0x84: rep = "Ae"; break;
                case 0xB6: rep = "oe"; break;   case 0x96: rep = "Oe"; break;
                case 0xBC: rep = "ue"; break;   case 0x9C: rep = "Ue"; break;
                case 0x9F: rep = "ss"; break;
                case 0xA0: case 0xA1: case 0xA2: case 0xA3: rep = "a"; break;
                case 0xA8: case 0xA9: case 0xAA: case 0xAB: rep = "e"; break;
                case 0xAC: case 0xAD: case 0xAE: case 0xAF: rep = "i"; break;
                case 0xB2: case 0xB3: case 0xB4: case 0xB5: rep = "o"; break;
                case 0xB9: case 0xBA: case 0xBB: rep = "u"; break;
                case 0xA7: rep = "c"; break;    case 0xB1: rep = "n"; break;
            }
        } else if (c == 0xC2) {
            if (c2 == 0xB0) rep = "";           // Grad wird gezeichnet, nicht gesetzt
            else if (c2 == 0xB7) rep = " ";     // Mittelpunkt
            else if (c2 == 0xA0) rep = " ";     // geschuetztes Leerzeichen
        }
        if (rep) { while (*rep && o + 1 < sizeof(buf)) buf[o++] = *rep++; }
        p += (c >= 0xE0) ? 3 : 2;               // Unbekanntes ueberspringen
    }
    buf[o] = 0;
    return buf;
}

void setFont(Font f) {
    s_font = f;
    s_g.setFont(f == Font::Small ? &TomThumb : nullptr);
    s_g.setTextSize(1);
}

uint16_t textWidth(Font f, const String& s) {
    setFont(f);
    int16_t x1, y1; uint16_t w, h;
    s_g.getTextBounds(ascii(s), 0, 0, &x1, &y1, &w, &h);
    return w;
}

void text(Font f, int16_t x, int16_t y, const String& s, uint32_t color) {
    setFont(f);
    s_g.setTextColor(rgb(color));
    s_g.setCursor(x, y);
    s_g.print(ascii(s));
}

void textCentered(Font f, int16_t y, const String& s, uint32_t color) {
    text(f, (int16_t)((Board::WIDTH - textWidth(f, s)) / 2), y, s, color);
}

void textCenteredIn(Font f, int16_t x0, int16_t y0, int16_t w, int16_t h,
                    const String& s, uint32_t color) {
    setFont(f);
    int16_t x1, y1; uint16_t tw, th;
    s_g.getTextBounds(ascii(s), 0, 0, &x1, &y1, &tw, &th);
    // x1/y1 sind der Abstand vom Cursor zur ersten leuchtenden Spalte/Zeile
    text(f, (int16_t)(x0 + (w - (int16_t)tw) / 2 - x1),
            (int16_t)(y0 + (h - (int16_t)th) / 2 - y1), s, color);
}

void setOffset(int16_t dx, int16_t dy) { s_dx = dx; s_dy = dy; }

void textScroll(Font f, int16_t x, int16_t y, int16_t w,
                const String& s, uint32_t color, uint32_t phase_ms) {
    const uint16_t tw = textWidth(f, s);
    if (tw <= w) {
        text(f, x + (w - tw) / 2, y, s, color);
        return;
    }
    // Adafruit_GFX kann nicht clippen. Was aus dem Fenster laeuft, wird
    // hinterher schwarz uebermalt - und zwar ueber die volle Hoehe.
    // Deshalb: textScroll() IMMER vor allem anderen zeichnen, sonst radiert
    // die Maske Inhalt links und rechts des Fensters wieder weg.
    const uint16_t gap  = 6;
    const uint16_t span = tw + gap;
    const int16_t  off  = (int16_t)((phase_ms / 40) % span);
    text(f, x - off, y, s, color);
    text(f, x - off + span, y, s, color);
    s_g.fillRect(0, 0, x, Board::HEIGHT, 0);
    s_g.fillRect(x + w, 0, Board::WIDTH - (x + w), Board::HEIGHT, 0);
}

uint32_t pixelAt(uint8_t x, uint8_t y) {
    const uint16_t idx = y * Board::WIDTH + ((y & 1) ? (Board::WIDTH - 1 - x) : x);
    const CRGB& c = s_leds[idx];
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
}

uint16_t ldrRaw() { return Sensors::ldrRaw(); }

uint8_t brightness() { return s_bri; }

void updateBrightness() {
    if (!g_config.auto_brightness) {
        s_bri = g_config.brightness;
        FastLED.setBrightness(s_bri);
        return;
    }
    // Traege nachfuehren, sonst zuckt das Panel bei jeder Handbewegung.
    static float avg = -1;
    const float raw = (float)Sensors::ldrRaw();
    avg = (avg < 0) ? raw : (avg * 0.92f + raw * 0.08f);
    const float norm = constrain(avg / (float)max<uint16_t>(g_config.ldr_scale, 1), 0.0f, 1.0f);
    const float lo = g_config.min_brightness, hi = g_config.brightness;
    s_bri = (uint8_t)constrain(lo + (hi - lo) * powf(norm, g_config.ldr_gamma), 1.0f, 255.0f);
    FastLED.setBrightness(s_bri);
}

}  // namespace Panel
