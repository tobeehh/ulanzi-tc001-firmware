#include "FuelProvider.h"
#include "HttpsHelper.h"
#include "../config/Config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <algorithm>
#include <time.h>

namespace FuelProvider {

bool fetchHamburg(FuelSnapshot& out) {
    out.valid = false;
    out.stations.clear();
    out.fuel_type = g_config.fuel.fuel_type;
    if (g_config.fuel.api_key.length() == 0) return false;
    char buf[256];
    // Use the legacy v1 list endpoint instead of v4 stations/search: v4 returns
    // ~90 KB (all stations × all three fuel types per station), which exceeds
    // what http.getString() can reliably dechunk over TLS on a fragmented
    // ESP32 heap → truncation → InvalidInput. v1 filters by fuel_type
    // server-side and returns a flat "price" field; for a 5-km Hamburg radius
    // the body is ~10 KB, well within reach.
    snprintf(buf, sizeof(buf),
             "https://creativecommons.tankerkoenig.de/json/list.php"
             "?lat=%.4f&lng=%.4f&rad=%.1f&sort=price&type=%s&apikey=%s",
             g_config.fuel.lat, g_config.fuel.lon,
             g_config.fuel.radius_km, g_config.fuel.fuel_type.c_str(),
             g_config.fuel.api_key.c_str());

    Https::Response r = Https::get(buf);
    if (!r.ok()) { Serial.printf("[Fuel] HTTP %d\n", r.code); return false; }

    JsonDocument doc;
    DeserializationError jerr = deserializeJson(doc, r.body);
    if (jerr) { Serial.printf("[Fuel] parse err: %s\n", jerr.c_str()); return false; }
    if (!(doc["ok"] | false)) {
        Serial.printf("[Fuel] API error: %s\n", (const char*)(doc["message"] | "?"));
        return false;
    }
    JsonArray stations = doc["stations"].as<JsonArray>();
    for (JsonObject s : stations) {
        if (out.stations.size() >= g_config.fuel.max_stations) break;
        FuelStation st;
        st.name        = (const char*)(s["name"]   | "");
        st.brand       = (const char*)(s["brand"]  | "");
        st.street      = (const char*)(s["street"] | "");
        st.distance_km = s["dist"]  | 0.0f;
        st.price       = s["price"] | 0.0f;
        if (st.price > 0.01f) out.stations.push_back(st);
    }
    time_t now = time(nullptr);
    struct tm tm; localtime_r(&now, &tm);
    char ts[8]; snprintf(ts, sizeof(ts), "%02d:%02d", tm.tm_hour, tm.tm_min);
    out.last_update = ts;
    out.valid = !out.stations.empty();
    return out.valid;
}

}
