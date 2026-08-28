#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>

// Konfiguration, persistiert als /config.json auf LittleFS.
//
// Bewusst feldgleich mit dem e-Ink-Dashboard gehalten: die Structs cowboy,
// weather und hvv heissen dort genauso, damit die restlichen Provider spaeter
// ohne Umbenennen dazukommen koennen. Nur die Displaykonfiguration ist neu -
// statt 1..4 e-Ink-Panels gibt es hier genau ein 32x8-Panel.
struct AppConfig {
    // --- WiFi ---
    String wifi_ssid;
    String wifi_password;
    String hostname = "ulanzi";          // mDNS -> ulanzi.local

    // --- Cowboy ---
    struct CowboyCfg {
        String email;
        String password;
        uint16_t range_at_100_km = 50;
    } cowboy;

    // --- Wetter (Open-Meteo, kein Key) ---
    struct WeatherCfg {
        float lat = 53.59f;
        float lon = 10.00f;
        String name = "Hamburg";
    } weather;

    // --- HVV GTI ---
    struct HvvCfg {
        String gti_user;
        String gti_password;
        struct Station {
            String station_id;
            String display_name;
            uint8_t max_departures = 5;
        };
        std::vector<Station> stations;
    } hvv;

    // --- Stadtreinigung Hamburg (ICS-Kalender) ---
    struct WasteCfg {
        String hn_id;               // interne Hausnummern-ID des Abfuhrkalenders
        String address_hint;
        uint8_t max_entries = 5;
    } waste;

    // --- Tankerkoenig ---
    struct FuelCfg {
        String api_key;
        float lat = 53.5944f;
        float lon = 10.0008f;
        float radius_km = 3.0f;
        String fuel_type = "e10";
        uint8_t max_stations = 5;
    } fuel;

    // --- Pegelonline ---
    struct PegelCfg {
        std::vector<String> station_uuids = { "d488c5cc-4de9-4631-8ce1-0db0e700b546" };
        std::vector<String> station_names = { "St. Pauli" };
    } pegel;

    // --- DWD Pollenflug ---
    struct PollenCfg {
        uint16_t partregion_id = 12;   // 12 = Geest, S-H und Hamburg
        String region_name = "Hamburg";
    } pollen;

    // --- Panel ---
    uint8_t  brightness      = 80;    // Obergrenze bei Autoregelung, sonst fest
    uint8_t  min_brightness  = 8;     // Untergrenze im Dunkeln
    bool     auto_brightness = true;
    float    ldr_gamma       = 0.6f;  // <1 hellt frueh auf, >1 haelt laenger dunkel
    uint16_t ldr_scale       = 2600;  // Rohwert, der als "voll hell" gilt
    uint16_t app_seconds     = 8;     // Verweildauer je App
    bool     auto_rotate     = true;

    // Abgeschaltete Apps, ueber ihren Namen. Als Ausschlussliste gefuehrt,
    // damit spaeter dazukommende Apps von selbst an sind.
    std::vector<String> apps_off;
    bool appEnabled(const char* name) const {
        for (const auto& n : apps_off) if (n == name) return false;
        return true;
    }
    void setAppEnabled(const char* name, bool on);

    // --- Messfuehler ---
    struct SensorCfg {
        float battery_ratio = 1.79f;  // Spannungsteiler an GPIO34
        float temp_offset   = -12.0f; // SHT3x sitzt neben den LEDs
        float hum_offset    = 0.0f;
    } sensors;

    bool load();
    bool save() const;
    void toJson(JsonObject& out) const;
    void fromJson(const JsonObject& in);
    bool hasWifi() const { return wifi_ssid.length() > 0; }
};

extern AppConfig g_config;
