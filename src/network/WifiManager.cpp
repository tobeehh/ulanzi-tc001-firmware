#include "WifiManager.h"
#include "../config/Config.h"
#include <WiFi.h>
#include <ESPmDNS.h>

namespace WifiManager {

static State s_state = State::Booting;
static uint32_t s_lastTry = 0;

static constexpr const char* AP_SSID = "ulanzi-setup";

static void startAp() {
    Serial.println(F("[WiFi] Starting AP mode for onboarding."));
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID);
    Serial.printf("[WiFi] AP IP: %s\n", WiFi.softAPIP().toString().c_str());
    s_state = State::AP;
}

static bool connectSta(uint32_t timeout_ms = 15000) {
    if (g_config.wifi_ssid.length() == 0) return false;
    Serial.printf("[WiFi] Connecting to %s...\n", g_config.wifi_ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(g_config.hostname.c_str());
    WiFi.begin(g_config.wifi_ssid.c_str(), g_config.wifi_password.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeout_ms) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("[WiFi] STA connect failed."));
        return false;
    }
    Serial.printf("[WiFi] Connected. IP: %s\n", WiFi.localIP().toString().c_str());
    // NTP — Hamburg timezone (CET/CEST). Many providers (HAM Airport, BMW,
    // Calendar) rely on the device clock being set.
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");
    Serial.println(F("[WiFi] NTP started (Europe/Berlin)."));
    if (MDNS.begin(g_config.hostname.c_str())) {
        MDNS.addService("http", "tcp", 80);
        Serial.printf("[WiFi] mDNS started: http://%s.local\n", g_config.hostname.c_str());
    }
    s_state = State::STA;
    return true;
}

void begin() {
    if (!connectSta()) startAp();
    s_lastTry = millis();
}

void loop() {
    if (s_state == State::STA && WiFi.status() != WL_CONNECTED) {
        if (millis() - s_lastTry > 30000) {
            Serial.println(F("[WiFi] Reconnecting..."));
            s_lastTry = millis();
            connectSta(8000);
        }
    }
}

State state() { return s_state; }

String currentIp() {
    if (s_state == State::STA) return WiFi.localIP().toString();
    if (s_state == State::AP)  return WiFi.softAPIP().toString();
    return String();
}

}  // namespace WifiManager
