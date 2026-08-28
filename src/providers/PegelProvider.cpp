#include "PegelProvider.h"
#include "HttpsHelper.h"
#include "../config/Config.h"
#include <ArduinoJson.h>
#include <time.h>

namespace PegelProvider {

const char* stateName(PegelReading::State s) {
    switch (s) {
        case PegelReading::State::Normal:          return "Normal";
        case PegelReading::State::Erhoeht:         return "Erhöht";
        case PegelReading::State::Sturmflut:       return "Sturmflut";
        case PegelReading::State::SchwerSturmflut: return "schwere Sturmflut";
        default:                                    return "-";
    }
}

// Hamburg St. Pauli thresholds (cm above PNP):
//   normal     ~ 380..720
//   erhöht     ~ 720..850
//   Sturmflut  ~ 850..950
//   schwere Sturmflut  > 950
static PegelReading::State classify(int16_t cm) {
    if (cm < 720)  return PegelReading::State::Normal;
    if (cm < 850)  return PegelReading::State::Erhoeht;
    if (cm < 950)  return PegelReading::State::Sturmflut;
    return PegelReading::State::SchwerSturmflut;
}

static bool fetchOne(const String& uuid, const String& name, PegelReading& r) {
    String url = "https://www.pegelonline.wsv.de/webservices/rest-api/v2/stations/"
               + uuid + "/W/measurements.json?start=PT2H";
    Https::Response resp = Https::get(url);
    if (!resp.ok()) return false;
    JsonDocument doc;
    if (deserializeJson(doc, resp.body)) return false;
    JsonArray arr = doc.as<JsonArray>();
    if (arr.size() < 2) return false;
    JsonObject first = arr[0].as<JsonObject>();
    JsonObject last  = arr[arr.size() - 1].as<JsonObject>();
    r.station_uuid = uuid;
    r.station_name = name;
    // Pegelonline liefert den Messwert als Fliesskommazahl ("value": 510.0).
    // ArduinoJson gibt bei "| 0" den Vorgabewert zurueck, wenn der gespeicherte
    // Typ kein Integer ist - damit stand hier stumm 0 cm bei korrektem
    // Zeitstempel. Also als float lesen und selbst runden.
    const float v_last  = last["value"]  | 0.0f;
    const float v_first = first["value"] | 0.0f;
    r.cm           = (int16_t)lroundf(v_last);
    r.delta_2h     = (int16_t)lroundf(v_last - v_first);
    const char* ts = last["timestamp"] | "";
    if (strlen(ts) >= 16) r.last_ts = String(ts + 11).substring(0, 5);
    r.state        = classify(r.cm);
    r.valid        = true;
    return true;
}

bool fetchAll(PegelSnapshot& out) {
    out.valid = false;
    out.readings.clear();
    for (size_t i = 0; i < g_config.pegel.station_uuids.size(); ++i) {
        PegelReading r;
        String n = (i < g_config.pegel.station_names.size())
                     ? g_config.pegel.station_names[i] : g_config.pegel.station_uuids[i];
        if (fetchOne(g_config.pegel.station_uuids[i], n, r)) out.readings.push_back(r);
    }
    time_t now = time(nullptr);
    struct tm tm; localtime_r(&now, &tm);
    char buf[8]; snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
    out.last_update = buf;
    out.valid = !out.readings.empty();
    return out.valid;
}

}
