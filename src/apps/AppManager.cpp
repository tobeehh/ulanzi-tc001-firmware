#include "AppManager.h"
#include "../config/Config.h"
#include "../hal/Panel.h"
#include "../hal/Sensors.h"
#include "../display/ButtonFx.h"
#include <WiFi.h>

namespace AppManager {

static std::vector<App*> s_apps;
static uint8_t  s_idx = 0;
static uint32_t s_last_switch = 0;
static bool     s_rotate = true;
static SemaphoreHandle_t s_mtx = nullptr;
static volatile bool s_force_refresh = false;
static uint32_t s_switch_at = 0;
static int8_t   s_switch_dir = 0;

// Zeitpunkt des letzten erfolgreichen Fetch je App, parallel zu s_apps.
static std::vector<uint32_t> s_last_fetch;

Lock::Lock()  { if (s_mtx) xSemaphoreTake(s_mtx, portMAX_DELAY); }
Lock::~Lock() { if (s_mtx) xSemaphoreGive(s_mtx); }

void add(App* a) {
    s_apps.push_back(a);
    s_last_fetch.push_back(0);
}

App*    current()      { return s_apps.empty() ? nullptr : s_apps[s_idx]; }
uint8_t currentIndex() { return s_idx; }
uint8_t count()        { return (uint8_t)s_apps.size(); }
const char* nameAt(uint8_t i) { return i < s_apps.size() ? s_apps[i]->name() : "-"; }
bool        readyAt(uint8_t i) { return i < s_apps.size() && s_apps[i]->ready(); }
String      statusAt(uint8_t i) { Lock l; return i < s_apps.size() ? s_apps[i]->status() : String(); }
bool     rotating()   { return s_rotate; }
uint32_t switchedAt() { return s_switch_at; }
int8_t   switchDir()  { return s_switch_dir; }
void    requestRefresh() { s_force_refresh = true; }

void show(uint8_t idx) {
    if (s_apps.empty()) return;
    s_idx = idx % s_apps.size();
    s_last_switch = millis();
    s_switch_at = s_last_switch;
    s_switch_dir = 0;
    s_apps[s_idx]->onShow();
}

// Beim Weiterschalten werden Apps ohne Daten uebersprungen - ein leeres Panel
// ist schlechter als gar kein Turn. Der Zaehler verhindert eine Endlosschleife,
// solange noch nichts geladen ist.
static void step(int8_t dir) {
    if (s_apps.empty()) return;
    for (uint8_t tries = 0; tries < s_apps.size(); tries++) {
        s_idx = (uint8_t)((s_idx + dir + s_apps.size()) % s_apps.size());
        if (g_config.appEnabled(s_apps[s_idx]->name()) && s_apps[s_idx]->ready()) break;
    }
    s_last_switch = millis();
    s_switch_at = s_last_switch;
    s_switch_dir = dir;
    s_apps[s_idx]->onShow();
}

void next()     { step(+1); }
void previous() { step(-1); }

void handleButton(Buttons::Id id, bool long_press) {
    if (s_apps.empty()) return;
    // Jede Taste quittiert an ihrer eigenen Spalte - das ist der Teil, der
    // die Bedienung ueberhaupt erst spuerbar macht.
    const uint32_t acc = s_apps[s_idx]->accent();
    ButtonFx::trigger(id, acc,
                      id == Buttons::Id::Mid ? ButtonFx::Kind::Curtain
                                             : ButtonFx::Kind::Ripple);
    if (id == Buttons::Id::Left  && !long_press) { previous(); return; }
    if (id == Buttons::Id::Right && !long_press) { next();     return; }
    if (id == Buttons::Id::Mid   && long_press) {
        s_rotate = !s_rotate;                 // Rotation anhalten / weiterlaufen
        s_last_switch = millis();
        return;
    }
    // Alles andere gehoert der App selbst - links/rechts lang, Mitte kurz.
    s_apps[s_idx]->onButton(id, long_press);
    s_last_switch = millis();                 // Bedienen verlaengert den Turn
}

// --- Datentask (Core 0) ---------------------------------------------------
static void dataTask(void*) {
    uint8_t sensor_tick = 0;
    for (;;) {
        // Messfuehler gehoeren hierher: der SHT3x braucht nach dem Messbefehl
        // 20 ms, das waere im Renderloop ein ausgelassenes Bild.
        if (sensor_tick == 0) Sensors::tick();
        sensor_tick = (sensor_tick + 1) % 4;
        if (WiFi.status() == WL_CONNECTED) {
            const uint32_t now = millis();
            for (size_t i = 0; i < s_apps.size(); i++) {
                // Abgeschaltete Apps fragen nichts ab - sonst laufen im
                // Hintergrund weiter Anmeldungen gegen fremde Dienste.
                if (!g_config.appEnabled(s_apps[i]->name())) continue;
                const bool forced = s_force_refresh && i == s_idx;
                const uint32_t due = s_last_fetch[i] + s_apps[i]->refreshIntervalMs();
                const bool never = s_last_fetch[i] == 0;
                if (!forced && !never && (int32_t)(now - due) < 0) continue;
                if (s_apps[i]->fetch()) {
                    s_last_fetch[i] = millis();
                } else {
                    // Fehlschlag nicht sofort wiederholen, sonst haemmert die
                    // App bei kaputten Zugangsdaten im Sekundentakt gegen die API.
                    s_last_fetch[i] = millis() - s_apps[i]->refreshIntervalMs() + 30000;
                }
                if (forced) s_force_refresh = false;
                vTaskDelay(pdMS_TO_TICKS(50));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void begin() {
    s_mtx = xSemaphoreCreateMutex();
    s_rotate = g_config.auto_rotate;
    s_last_switch = millis();
    xTaskCreatePinnedToCore(dataTask, "data", 12288, nullptr, 1, nullptr, 0);
}

void tick() {
    if (s_apps.empty()) return;
    if (s_rotate && millis() - s_last_switch > (uint32_t)g_config.app_seconds * 1000UL) {
        next();
    }
}

}  // namespace AppManager
