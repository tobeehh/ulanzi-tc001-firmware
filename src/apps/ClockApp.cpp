#include "ClockApp.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"
#include <time.h>

static const char* WD_SHORT[7] = {"So","Mo","Di","Mi","Do","Fr","Sa"};
static const char* WD_LONG[7]  = {"Sonntag","Montag","Dienstag","Mittwoch",
                                  "Donnerstag","Freitag","Samstag"};

static bool localNow(struct tm& t) { return getLocalTime(&t, 5); }

bool ClockApp::ready() const {
    struct tm t;
    return getLocalTime(&t, 5) && t.tm_year > 100;   // vor NTP steht 1970
}

uint32_t ClockApp::accent() const { return 0x6EA8FF; }

String ClockApp::status() const {
    struct tm t;
    if (!getLocalTime((struct tm*)&t, 5)) return String();
    char buf[48];
    snprintf(buf, sizeof(buf), "%s, %02d.%02d.%04d  %02d:%02d:%02d",
             WD_LONG[t.tm_wday % 7], t.tm_mday, t.tm_mon + 1, t.tm_year + 1900,
             t.tm_hour, t.tm_min, t.tm_sec);
    return String(buf);
}

void ClockApp::onButton(Buttons::Id id, bool long_press) {
    if (id == Buttons::Id::Mid && !long_press) detail_ = (detail_ + 1) % 3;
}

void ClockApp::draw(uint32_t now) {
    struct tm t;
    if (!localNow(t)) {
        Panel::textCenteredIn(Panel::Font::Small, 0, 0, Board::WIDTH, Board::HEIGHT,
                              "--:--", 0x303030);
        return;
    }
    const uint32_t col = 0xC8D2E0;

    if (detail_ == 0) {
        // Stunden und Minuten getrennt setzen, damit der Doppelpunkt von Hand
        // kommt: nur so kann er im Sekundentakt blinken.
        char hh[3], mm[3];
        snprintf(hh, sizeof(hh), "%02d", t.tm_hour);
        snprintf(mm, sizeof(mm), "%02d", t.tm_min);
        const uint16_t wh = Panel::textWidth(Panel::Font::Big, hh);
        const uint16_t wm = Panel::textWidth(Panel::Font::Big, mm);
        const int16_t  x0 = (int16_t)((Board::WIDTH - (wh + 3 + wm)) / 2);
        Panel::text(Panel::Font::Big, x0, 0, hh, col);
        Panel::text(Panel::Font::Big, (int16_t)(x0 + wh + 3), 0, mm, col);
        if (t.tm_sec & 1) {
            const uint16_t c = Panel::rgb(accent());
            Panel::gfx().drawPixel((int16_t)(x0 + wh + 1), 2, c);
            Panel::gfx().drawPixel((int16_t)(x0 + wh + 1), 4, c);
        }
    } else if (detail_ == 1) {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d.%d", t.tm_mday, t.tm_mon + 1);
        Panel::textCenteredIn(Panel::Font::Big, 0, 0, Board::WIDTH, 7, buf, col);
    } else {
        char buf[24];
        snprintf(buf, sizeof(buf), "%s %d.%d.", WD_LONG[t.tm_wday % 7],
                 t.tm_mday, t.tm_mon + 1);
        Panel::textScroll(Panel::Font::Small, 0, 5, Board::WIDTH, buf, col, now);
    }

    // Unterste Zeile: die Woche als sieben Striche, der heutige hell. Montag
    // links - so, wie ein Kalender hier gelesen wird, nicht wie tm_wday zaehlt.
    const uint8_t today = (uint8_t)((t.tm_wday + 6) % 7);   // 0 = Montag
    for (uint8_t i = 0; i < 7; i++) {
        const int16_t x = (int16_t)(2 + i * 4);
        const uint16_t c = Panel::rgb(i == today ? accent()
                                    : (i >= 5 ? 0x2A1A1A : 0x1E2229));
        Panel::gfx().drawFastHLine(x, 7, 3, c);
    }
}
