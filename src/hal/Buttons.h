#pragma once
#include <Arduino.h>

// Die drei Tasten auf der Oberseite. Anders als unter AWTRIX gehoeren sie
// hier ganz der Firmware: kein erzwungenes Weiterrotieren, kein "nur wenn die
// App sichtbar ist". Long-Press gibt es, weil drei Tasten sonst zu wenig sind.
namespace Buttons {

enum class Id : uint8_t { Left = 0, Mid = 1, Right = 2 };

struct Event {
    Id   id;
    bool long_press;
};

void begin();
// Liefert true, wenn seit dem letzten Aufruf ein Ereignis anlag.
bool poll(Event& out);

// Spaltenmitte der jeweiligen Taste auf dem 32er-Panel. Am Geraet eingemessen
// (Leuchtspalte wandern lassen, Taste druecken): links 11, rechts 20, die
// Mitte sitzt auf der Panelmitte.
constexpr uint8_t COLUMN[3] = {11, 16, 20};

}  // namespace Buttons
