#include "Sensors.h"
#include "Board.h"
#include "../config/Config.h"
#include <Wire.h>

namespace Sensors {

static constexpr uint8_t SHT_ADDR = 0x44;

static float    s_volts = NAN;
static float    s_temp  = NAN;
static float    s_hum   = NAN;
static bool     s_has_sht = false;
static uint16_t s_ldr = 0;

void begin() {
    analogSetPinAttenuation(Board::PIN_BATTERY, ADC_11db);
    Wire.begin(Board::PIN_I2C_SDA, Board::PIN_I2C_SCL, 100000);
    Wire.beginTransmission(SHT_ADDR);
    s_has_sht = (Wire.endTransmission() == 0);
}

bool hasSht() { return s_has_sht; }

static void readSht() {
    if (!s_has_sht) return;
    Wire.beginTransmission(SHT_ADDR);
    Wire.write(0x2C); Wire.write(0x06);          // Einzelmessung, hohe Guete
    if (Wire.endTransmission() != 0) return;
    delay(20);                                    // Messdauer laut Datenblatt
    if (Wire.requestFrom((int)SHT_ADDR, 6) != 6) return;
    uint8_t b[6];
    for (uint8_t i = 0; i < 6; i++) b[i] = Wire.read();
    const uint16_t rawT = ((uint16_t)b[0] << 8) | b[1];
    const uint16_t rawH = ((uint16_t)b[3] << 8) | b[4];
    // Der Fuehler sitzt neben 256 LEDs und misst deshalb zu warm; der
    // Abgleich steckt in der Konfiguration (AWTRIX fuhr hier -12 K).
    s_temp = -45.0f + 175.0f * (float)rawT / 65535.0f + g_config.sensors.temp_offset;
    s_hum  = 100.0f * (float)rawH / 65535.0f + g_config.sensors.hum_offset;
}

void tick() {
    s_ldr = analogRead(Board::PIN_LDR);
    const uint32_t mv = analogReadMilliVolts(Board::PIN_BATTERY);
    const float v = mv * g_config.sensors.battery_ratio / 1000.0f;
    s_volts = isnan(s_volts) ? v : (s_volts * 0.8f + v * 0.2f);   // glaetten
    readSht();
}

uint16_t ldrRaw()      { return s_ldr; }
float    batteryVolts(){ return s_volts; }
float    temperature() { return s_temp; }
float    humidity()    { return s_hum; }

uint8_t batteryPercent() {
    if (isnan(s_volts)) return 0;
    // Grobe Kennlinie einer einzelnen Li-Ion-Zelle; unter Last verschiebt sich
    // das, fuer eine Anzeige in Zehnerschritten reicht es.
    static const float V[] = {3.30f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const uint8_t P[] = {   0,    10,    30,    50,    70,    85,    95,   100};
    if (s_volts <= V[0]) return 0;
    for (uint8_t i = 1; i < 8; i++) {
        if (s_volts < V[i]) {
            const float f = (s_volts - V[i-1]) / (V[i] - V[i-1]);
            return (uint8_t)(P[i-1] + f * (P[i] - P[i-1]));
        }
    }
    return 100;
}

}  // namespace Sensors
