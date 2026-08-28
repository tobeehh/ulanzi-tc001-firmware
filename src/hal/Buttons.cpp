#include "Buttons.h"
#include "Board.h"

namespace Buttons {

static constexpr uint8_t PIN[3] = {Board::PIN_BTN_LEFT, Board::PIN_BTN_MID, Board::PIN_BTN_RIGHT};
static constexpr uint16_t DEBOUNCE_MS = 25;
static constexpr uint16_t LONG_MS     = 650;

static bool     s_down[3]      = {false, false, false};
static uint32_t s_since[3]     = {0, 0, 0};
static bool     s_long_sent[3] = {false, false, false};

void begin() {
    for (uint8_t i = 0; i < 3; i++) pinMode(PIN[i], INPUT_PULLUP);
}

bool poll(Event& out) {
    const uint32_t now = millis();
    for (uint8_t i = 0; i < 3; i++) {
        const bool down = digitalRead(PIN[i]) == LOW;   // active low
        if (down != s_down[i]) {
            if (now - s_since[i] < DEBOUNCE_MS) continue;
            s_down[i]  = down;
            s_since[i] = now;
            if (down) {
                s_long_sent[i] = false;
            } else if (!s_long_sent[i]) {
                // Loslassen vor der Langdruckschwelle = kurzer Druck
                out = {(Id)i, false};
                return true;
            }
        } else if (down && !s_long_sent[i] && now - s_since[i] >= LONG_MS) {
            // Langdruck feuert schon beim Halten, nicht erst beim Loslassen -
            // so bekommt man die Rueckmeldung, waehrend der Finger noch liegt.
            s_long_sent[i] = true;
            out = {(Id)i, true};
            return true;
        }
    }
    return false;
}

}  // namespace Buttons
