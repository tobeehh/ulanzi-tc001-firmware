#pragma once
#include <Arduino.h>

// Die verbauten Messfuehler des TC001: Lichtsensor, Akkuspannung und der
// SHT3x auf dem I2C-Bus. Gelesen wird im Datentask, nie im Renderloop - der
// SHT3x braucht nach dem Messbefehl rund 20 ms, das waere ein ausgelassenes
// Bild.
namespace Sensors {

void begin();
void tick();          // ~alle paar Sekunden aus dem Datentask

uint16_t ldrRaw();          // 0..4095
float    batteryVolts();
uint8_t  batteryPercent();
float    temperature();     // Grad C, NAN wenn kein Sensor antwortet
float    humidity();        // %, NAN wenn kein Sensor antwortet
bool     hasSht();

}  // namespace Sensors
