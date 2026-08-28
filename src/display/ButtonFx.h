#pragma once
#include <Arduino.h>
#include "../hal/Buttons.h"

// Tastenrueckmeldung, die von der gedrueckten Taste ausgeht.
//
// Uebernommen aus der Busy-App, die vorher als Berry-Skript auf dem Geraet
// lief: eine Ringwelle aus der Spalte der Taste, beim Mittelknopf zusaetzlich
// ein Vorhang aus der Mitte. Weil die Tasten bei 11/16/20 nur fuenf Pixel
// auseinanderliegen, bleibt die Welle bewusst klein - sonst sind links und
// rechts nicht zu unterscheiden.
namespace ButtonFx {

enum class Kind : uint8_t { Ripple, Curtain };

void trigger(Buttons::Id id, uint32_t color, Kind kind = Kind::Ripple);
// Nach dem Appinhalt aufrufen: legt sich darueber.
void draw(uint32_t now);

}  // namespace ButtonFx
