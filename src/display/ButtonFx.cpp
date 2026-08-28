#include "ButtonFx.h"
#include "../hal/Panel.h"
#include "../hal/Board.h"

namespace ButtonFx {

static uint32_t s_at = 0;
static uint32_t s_col = 0xFFFFFF;
static uint8_t  s_x = Board::WIDTH / 2;
static Kind     s_kind = Kind::Ripple;

static constexpr uint16_t LIFE_MS = 420;

void trigger(Buttons::Id id, uint32_t color, Kind kind) {
    s_at = millis();
    s_x = Buttons::COLUMN[(uint8_t)id];
    s_col = color ? color : 0xFFFFFF;
    s_kind = kind;
}

void draw(uint32_t now) {
    if (!s_at) return;
    const uint32_t age = now - s_at;
    if (age >= LIFE_MS) { s_at = 0; return; }
    const uint8_t f = (uint8_t)(255 - age * 255 / LIFE_MS);

    if (s_kind == Kind::Curtain) {
        // Vorhang faehrt aus der Mitteltaste nach beiden Seiten auf
        const int16_t hw = (int16_t)(age * Board::WIDTH / LIFE_MS);
        Panel::gfx().fillRect((int16_t)s_x - hw, 0, hw * 2, Board::HEIGHT,
                              Panel::rgb(Panel::dim(s_col, f / 3)));
    }
    // Ringwelle: Mittelpunkt liegt auf der Oberkante, also genau dort, wo die
    // Taste sitzt - sichtbar ist die untere Haelfte, die nach unten auslaeuft.
    const int16_t r = (int16_t)(age * 13 / LIFE_MS);
    Panel::gfx().drawCircle(s_x, 0, r,     Panel::rgb(Panel::dim(s_col, f)));
    Panel::gfx().drawCircle(s_x, 0, r + 1, Panel::rgb(Panel::dim(s_col, f / 3)));
}

}  // namespace ButtonFx
