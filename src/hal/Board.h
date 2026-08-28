#pragma once
// Pinbelegung des Ulanzi TC001 (ESP32-WROOM-32D).
// Quelle: github.com/rroels/ulanzi_tc001_hardware
namespace Board {
constexpr uint8_t PIN_MATRIX   = 32;   // WS2812B-Mini, 256 LEDs, 8x32 serpentine
constexpr uint8_t PIN_BTN_LEFT = 26;   // active low
constexpr uint8_t PIN_BTN_MID  = 27;
constexpr uint8_t PIN_BTN_RIGHT= 14;
constexpr uint8_t PIN_LDR      = 35;   // GL5516 an ADC7
constexpr uint8_t PIN_BUZZER   = 15;   // nicht floaten lassen -> Pfeifen
constexpr uint8_t PIN_BATTERY  = 34;   // ADC6, Spannungsteiler
constexpr uint8_t PIN_I2C_SDA  = 21;   // SHT3x @0x44, DS1307 @0x68
constexpr uint8_t PIN_I2C_SCL  = 22;
constexpr uint8_t WIDTH  = 32;
constexpr uint8_t HEIGHT = 8;
}
