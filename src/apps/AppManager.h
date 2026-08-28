#pragma once
#include <Arduino.h>
#include <vector>
#include "App.h"
#include "../hal/Buttons.h"

// Rotation, Tastenverteilung und der Datentask.
//
// Der Datentask ist der Grund, warum das hier ueberhaupt fluessig aussieht:
// HttpsHelper ist synchron, ein Cowboy-Login blockiert mehrere Sekunden. Auf
// dem e-Ink war das egal (das Panel braucht ohnehin 19 s), auf 256 LEDs mit
// 50 fps waere es ein Standbild. Also laeuft das Holen auf Core 0, das Malen
// auf Core 1, und dazwischen liegt ein Mutex.
namespace AppManager {

void begin();
void tick();                       // aus loop(), Core 1
void handleButton(Buttons::Id id, bool long_press);

void add(App* a);
App* current();
uint8_t currentIndex();
uint8_t count();
const char* nameAt(uint8_t idx);
bool        readyAt(uint8_t idx);
String      statusAt(uint8_t idx);
void    show(uint8_t idx);
void    next();
void    previous();
void    requestRefresh();          // erzwingt sofortiges Neuladen der aktiven App
bool     rotating();
uint32_t switchedAt();   // millis() des letzten Appwechsels
int8_t   switchDir();    // -1 nach links, +1 nach rechts, 0 = kein Wechsel

// RAII-Sperre um alles, was Datentask und Renderloop teilen.
class Lock {
public:
    Lock();
    ~Lock();
};

}  // namespace AppManager
