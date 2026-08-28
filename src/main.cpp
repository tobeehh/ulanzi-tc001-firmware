/*
 * Ulanzi TC001 - eigenstaendige Firmware (Pilot)
 *
 * Uebernommen aus dem e-Ink-Dashboard: providers/, network/WifiManager,
 * das Config-Muster. Neu ist alles, was mit 32x8 Pixeln zu tun hat.
 *
 * Aufteilung auf die beiden Kerne:
 *   Core 0  Datentask (AppManager) - HTTPS, TLS, JSON. Darf blockieren.
 *   Core 1  loop() - Tasten, Rotation, ~50 Frames/s auf die Matrix.
 */
#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>

#include "config/Config.h"
#include "hal/Board.h"
#include "hal/Panel.h"
#include "hal/Buttons.h"
#include "hal/Sensors.h"
#include "network/WifiManager.h"
#include "network/WebUI.h"
#include "apps/AppManager.h"
#include "display/ButtonFx.h"
#include "apps/ClockApp.h"
#include "apps/CowboyApp.h"
#include "apps/WeatherApp.h"
#include "apps/HvvApp.h"
#include "apps/WasteApp.h"
#include "apps/FuelApp.h"
#include "apps/PegelApp.h"
#include "apps/PollenApp.h"

static ClockApp   s_clock;
static CowboyApp  s_cowboy;
static WeatherApp s_weather;
static HvvApp     s_hvv;
static WasteApp   s_waste;
static FuelApp    s_fuel;
static PegelApp   s_pegel;
static PollenApp  s_pollen;

// 256 LEDs brauchen bei 800 kHz rund 7,7 ms Sendezeit; 40 fps lassen dem
// Netzwerkstack genug Luft, ohne dass Bewegung ruckelt.
static constexpr uint16_t FRAME_MS = 25;   // ~40 fps
static constexpr uint32_t SLIDE_MS = 260;  // Einfahren beim Appwechsel
static uint32_t s_last_frame = 0;

// Bis Daten da sind, zeigt das Panel die Uhrzeit - ein leeres Display sieht
// aus wie ein Defekt.
static void drawFallback(uint32_t now) {
    struct tm tmv;
    if (WifiManager::state() == WifiManager::State::AP) {
        Panel::textScroll(Panel::Font::Small, 0, 6, Board::WIDTH,
                          "WLAN einrichten: ulanzi-setup", 0xFFB000, now);
        return;
    }
    if (!getLocalTime(&tmv, 5)) {
        // Noch keine Zeit: wandernder Punkt als Lebenszeichen
        Panel::gfx().drawPixel((int16_t)((now / 90) % Board::WIDTH), 4,
                               Panel::rgb(0x303030));
        return;
    }
    char buf[6];
    snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    Panel::textCentered(Panel::Font::Big, 1, buf, 0x9099A8);
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println(F("\n=== ulanzi firmware boot ==="));

    if (!LittleFS.begin(true)) Serial.println(F("[FS] mount failed"));
    if (!g_config.load()) {
        Serial.println(F("[Cfg] defaults"));
        g_config.save();
    }

    Sensors::begin();
    Sensors::tick();          // damit die Autohelligkeit nicht bei 0 startet
    Panel::begin();
    Buttons::begin();

    // Bootzeichen: drei Punkte genau ueber den Tasten, damit sofort sichtbar
    // ist, dass die Firmware die Tasten kennt.
    Panel::clear();
    for (uint8_t i = 0; i < 3; i++)
        Panel::gfx().drawPixel(Buttons::COLUMN[i], 0, Panel::rgb(0x203040));
    Panel::textCentered(Panel::Font::Small, 6, "ulanzi", 0x2d6cdf);
    Panel::show();

    WifiManager::begin();
    WebUI::begin();

    AppManager::add(&s_clock);
    AppManager::add(&s_cowboy);
    AppManager::add(&s_weather);
    AppManager::add(&s_hvv);
    AppManager::add(&s_waste);
    AppManager::add(&s_fuel);
    AppManager::add(&s_pegel);
    AppManager::add(&s_pollen);
    AppManager::begin();
    AppManager::show(0);

    Serial.printf("[Boot] %u Apps, IP %s\n",
                  AppManager::count(), WifiManager::currentIp().c_str());
}

void loop() {
    WifiManager::loop();

    Buttons::Event ev;
    while (Buttons::poll(ev)) AppManager::handleButton(ev.id, ev.long_press);

    AppManager::tick();

    const uint32_t now = millis();
    if (now - s_last_frame < FRAME_MS) return;
    s_last_frame = now;

    Panel::updateBrightness();
    Panel::clear();

    // Beim Wechsel faehrt das neue Bild aus der Richtung herein, in die die
    // Taste zeigt. Der Versatz sitzt im Panel, die Apps merken davon nichts.
    const uint32_t sage = now - AppManager::switchedAt();
    int16_t dx = 0;
    if (AppManager::switchDir() && sage < SLIDE_MS) {
        const int16_t rest = (int16_t)(SLIDE_MS - sage);
        dx = (int16_t)(AppManager::switchDir() * rest * Board::WIDTH / (int16_t)SLIDE_MS);
    }
    Panel::setOffset(dx);

    App* a = AppManager::current();
    if (a && a->ready() && g_config.appEnabled(a->name())) a->draw(now);
    else                                                   drawFallback(now);

    Panel::setOffset(0);

    // Angehaltene Rotation: ein Punkt ueber der Mitteltaste, die sie umschaltet.
    if (!AppManager::rotating())
        Panel::gfx().drawPixel(Buttons::COLUMN[1], 7, Panel::rgb(0x303030));

    ButtonFx::draw(now);      // Tastenrueckmeldung liegt ueber allem
    Panel::show();
}
