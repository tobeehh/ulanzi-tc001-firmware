#include "WeatherProvider.h"
#include "HttpsHelper.h"
#include "../config/Config.h"
#include <ArduinoJson.h>

namespace WeatherProvider {

bool fetchSnapshot(WeatherSnapshot& snap) {
    snap.valid = false;
    String url = "https://api.open-meteo.com/v1/forecast"
                 "?latitude=" + String(g_config.weather.lat, 4)
               + "&longitude=" + String(g_config.weather.lon, 4)
               + "&current_weather=true"
               + "&daily=temperature_2m_max,temperature_2m_min,weathercode"
               + "&timezone=Europe%2FBerlin";
    Https::Response r = Https::get(url);
    if (!r.ok()) { Serial.printf("[Weather] HTTP %d\n", r.code); return false; }
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, r.body);
    if (err) { Serial.printf("[Weather] parse err: %s\n", err.c_str()); return false; }
    JsonObject cw = doc["current_weather"];
    snap.temperature_c = cw["temperature"] | 0.0f;
    snap.wind_kmh      = cw["windspeed"]   | 0.0f;
    snap.wind_dir_deg  = cw["winddirection"] | 0;
    snap.weather_code  = cw["weathercode"] | 0;
    snap.is_day        = (int)(cw["is_day"] | 1) != 0;
    JsonObject d = doc["daily"];
    JsonArray maxA = d["temperature_2m_max"];
    JsonArray minA = d["temperature_2m_min"];
    JsonArray codeA = d["weathercode"];
    if (maxA.size() >= 2) { snap.max_today = maxA[0]; snap.max_tomorrow = maxA[1]; }
    if (minA.size() >= 2) { snap.min_today = minA[0]; snap.min_tomorrow = minA[1]; }
    if (codeA.size() >= 2) snap.code_tomorrow = codeA[1];
    snap.valid = true;
    return true;
}

const char* describeCode(uint8_t c) {
    switch (c) {
        case 0:  return "klar";
        case 1:  return "heiter";
        case 2:  return "wolkig";
        case 3:  return "bedeckt";
        case 45: case 48: return "Nebel";
        case 51: case 53: case 55: return "Nieselregen";
        case 61: case 63: case 65: return "Regen";
        case 71: case 73: case 75: return "Schnee";
        case 80: case 81: case 82: return "Schauer";
        case 95: case 96: case 99: return "Gewitter";
        default: return "-";
    }
}

}  // namespace WeatherProvider
