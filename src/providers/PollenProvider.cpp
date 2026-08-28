#include "PollenProvider.h"
#include "HttpsHelper.h"
#include "../config/Config.h"
#include <ArduinoJson.h>
#include <time.h>

namespace PollenProvider {

// DWD strings: "0", "0-1", "1", "1-2", "2", "2-3", "3"
// We map to a 0..6 numeric value so the renderer can show e.g. 3 of 6 dots.
uint8_t parseLevel(const char* s) {
    if (!s) return 0;
    if (!strcmp(s, "0"))   return 0;
    if (!strcmp(s, "0-1")) return 1;
    if (!strcmp(s, "1"))   return 2;
    if (!strcmp(s, "1-2")) return 3;
    if (!strcmp(s, "2"))   return 4;
    if (!strcmp(s, "2-3")) return 5;
    if (!strcmp(s, "3"))   return 6;
    return 0;
}

const char* describe(uint8_t level) {
    switch (level) {
        case 0: return "keine";
        case 1: return "geringfügig";
        case 2: return "gering";
        case 3: return "mittel";
        case 4: return "mittel";
        case 5: return "hoch";
        case 6: return "hoch";
        default: return "-";
    }
}

bool fetch(PollenSnapshot& out) {
    out.valid = false;
    out.entries.clear();
    Https::Response r = Https::get("https://opendata.dwd.de/climate_environment/health/alerts/s31fg.json");
    if (!r.ok()) return false;
    JsonDocument doc;
    if (deserializeJson(doc, r.body)) return false;
    JsonArray content = doc["content"].as<JsonArray>();
    JsonObject region;
    for (JsonObject c : content) {
        if ((c["partregion_id"] | 0) == (int)g_config.pollen.partregion_id) {
            region = c; break;
        }
    }
    if (region.isNull()) return false;
    out.region_name = (const char*)(region["partregion_name"] | g_config.pollen.region_name.c_str());

    JsonObject pollens = region["Pollen"].as<JsonObject>();
    const char* names[] = { "Graeser", "Birke", "Erle", "Hasel", "Esche",
                             "Roggen", "Beifuss", "Ambrosia" };
    const char* nice[]  = { "Gräser", "Birke", "Erle", "Hasel", "Esche",
                             "Roggen", "Beifuß", "Ambrosia" };
    for (size_t i = 0; i < 8; ++i) {
        if (!pollens[names[i]].is<JsonObject>()) continue;
        PollenEntry e;
        e.name           = nice[i];
        e.today_level    = parseLevel(pollens[names[i]]["today"]    | "0");
        e.tomorrow_level = parseLevel(pollens[names[i]]["tomorrow"] | "0");
        out.entries.push_back(e);
    }
    // Sort by today level desc — highest pressure first.
    std::sort(out.entries.begin(), out.entries.end(),
              [](const PollenEntry& a, const PollenEntry& b){ return a.today_level > b.today_level; });

    time_t now = time(nullptr);
    struct tm tm; localtime_r(&now, &tm);
    char buf[16]; snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
    out.last_update = buf;
    out.valid = !out.entries.empty();
    return out.valid;
}

}
