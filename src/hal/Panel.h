#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <Adafruit_GFX.h>

// Das 32x8-Panel plus die Zeichenhilfen, die auf dieser Groesse ueberhaupt
// Sinn ergeben. Auf 256 Pixeln zaehlt jede Spalte, deshalb misst hier alles
// statt zu schaetzen - textWidth() vor jedem Zentrieren.
namespace Panel {

void begin();
void clear();
void show();                       // ein Frame rausschieben

Adafruit_GFX& gfx();

// Traegt eine 24-Bit-Farbe in die Bildpalette ein und liefert den Index, den
// Adafruit_GFX als "Farbe" durchreicht. Mehrere Farben nebeneinander sind
// ausdruecklich erlaubt; die Palette gilt bis zum naechsten clear().
uint16_t rgb(uint32_t hex);
uint32_t dim(uint32_t hex, uint8_t f);     // f = 0..255
uint32_t lerp(uint32_t a, uint32_t b, uint8_t t);

// Zwei Schriften: die klassische 5x7-GFX-Schrift fuer die eine grosse Zahl,
// TomThumb (3x5) fuer alles daneben. Beide messen vor dem Zeichnen.
enum class Font : uint8_t { Big, Small };
void     setFont(Font f);
uint16_t textWidth(Font f, const String& s);
// y ist bei Big die Oberkante, bei Small die Grundlinie - so wie die
// jeweilige Schrift es selbst definiert.
void text(Font f, int16_t x, int16_t y, const String& s, uint32_t color);
void textCentered(Font f, int16_t y, const String& s, uint32_t color);

// Zentriert in einer Box - waagerecht UND senkrecht, und zwar an den
// leuchtenden Pixeln, nicht am Cursor. TomThumb hat je Glyph einen Versatz,
// den getTextBounds als x1/y1 meldet; ohne den sitzt kurzer Text schief.
void textCenteredIn(Font f, int16_t x0, int16_t y0, int16_t w, int16_t h,
                    const String& s, uint32_t color);

// Verschiebt alles Folgende. Damit fahren beim Appwechsel ganze Bilder von
// der Seite herein, ohne dass eine App davon etwas wissen muss.
void setOffset(int16_t dx, int16_t dy = 0);

// Laufschrift in einem Fensterausschnitt. `phase_ms` kommt von millis(),
// damit die Bewegung an der Uhr haengt und nicht an der Framerate.
// WICHTIG: als erstes zeichnen - maskiert links und rechts die volle Hoehe.
void textScroll(Font f, int16_t x, int16_t y, int16_t w,
                const String& s, uint32_t color, uint32_t phase_ms);

// Helligkeit: entweder fest aus der Config oder gefuehrt vom LDR.
void updateBrightness();
uint8_t brightness();   // tatsaechlich gesetzter Wert, fuer die Anzeige
uint16_t ldrRaw();

// Framebuffer als 0xRRGGBB je Pixel, zeilenweise von links oben. Gedacht zum
// Nachsehen aus der Ferne - AWTRIX hatte dafuer /api/v1/display/screen, und
// ohne so etwas laesst sich ein Layout nur vor dem Geraet sitzend pruefen.
uint32_t pixelAt(uint8_t x, uint8_t y);

}  // namespace Panel
