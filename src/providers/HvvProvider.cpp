#include "HvvProvider.h"
#include "../config/Config.h"
#include "HttpsHelper.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <mbedtls/md.h>
#include <mbedtls/base64.h>
#include <time.h>

namespace HvvProvider {

static const char* GTI_URL = "https://gti.geofox.de/gti/public/departureList";

static String hmacSha1B64(const String& key, const String& msg) {
    uint8_t mac[20];
    const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, info, /*hmac=*/1);
    mbedtls_md_hmac_starts(&ctx, (const uint8_t*)key.c_str(), key.length());
    mbedtls_md_hmac_update(&ctx, (const uint8_t*)msg.c_str(), msg.length());
    mbedtls_md_hmac_finish(&ctx, mac);
    mbedtls_md_free(&ctx);
    uint8_t buf[40]; size_t olen = 0;
    mbedtls_base64_encode(buf, sizeof(buf), &olen, mac, sizeof(mac));
    return String((const char*)buf).substring(0, olen);
}

// Map HVV line type identifiers to our internal one-letter codes used by the
// renderer to pick a badge style.
// Der Liniennamen ist eindeutig: U3 ist U-Bahn, egal wie die API ihren
// simpleType nennt. Dient als Rueckfall, wenn die Typtabelle nicht greift.
static String typeFromLine(const String& line) {
    if (!line.length()) return "B";
    const char c = (char)toupper(line[0]);
    switch (c) {
        case 'S': return "S";
        case 'U': return "U";
        case 'A': return "S";   // AKN
        case 'M': return "M";
        case 'X': return "M";   // Schnell-/Expressbus
        case 'R': return "R";
        case 'I': return "I";
        case 'F': return "F";   // Faehre
        default:  return "B";
    }
}

static String typeFromHvv(const char* svc, const char* sub) {
    // Die GTI-API meldet fuer Schienenverkehr simpleType "TRAIN" und stellt
    // das Verkehrsmittel erst in shortInfo ("U", "S", "A", "RE") bereit.
    // Ohne diesen Zweig fiel jede U- und S-Bahn auf den Bus-Standard durch.
    if (svc && !strcmp(svc, "TRAIN") && sub && sub[0]) return typeFromLine(String(sub));
    if (svc && (!strcmp(svc, "S") || !strcmp(svc, "SBahn")))    return "S";
    if (svc && (!strcmp(svc, "U") || !strcmp(svc, "UBahn")))    return "U";
    if (svc && (!strcmp(svc, "AKN") || !strcmp(svc, "akn")))    return "S";
    if (svc && (!strcmp(svc, "Metrobus") || !strcmp(svc, "MET"))) return "M";
    if (svc && (!strcmp(svc, "Bus") || !strcmp(svc, "B")))      return "B";
    if (svc && (!strcmp(svc, "Schiff") || !strcmp(svc, "SHIP"))) return "F";
    if (svc && (!strcmp(svc, "RegionalBus")))                   return "B";
    if (svc && (strstr(svc, "Regional") || !strcmp(svc, "RB") || !strcmp(svc, "RE"))) return "R";
    if (sub && sub[0] == 'I') return "I";
    return "";   // nicht erkannt - der Aufrufer faellt auf den Liniennamen zurueck
}

bool fetchDepartures(const String& station_id, uint8_t max,
                     const String& display_name, HvvSnapshot& out) {
    out.valid = false;
    out.departures.clear();
    out.station_id   = station_id;
    out.station_name = display_name;
    if (g_config.hvv.gti_user.length() == 0 ||
        g_config.hvv.gti_password.length() == 0 ||
        station_id.length() == 0) {
        return false;
    }

    // Build request body. We send a station id (preferred); the GTI service
    // accepts {"station": {"id": "..."}} as well as name/city combos.
    JsonDocument req;
    JsonObject st = req["station"].to<JsonObject>();
    st["id"]   = station_id;
    st["type"] = "STATION";   // GTI rejects requests without this field
    JsonObject t = req["time"].to<JsonObject>();
    t["date"] = "heute";
    t["time"] = "jetzt";
    req["maxList"]      = max;
    req["maxTimeOffset"] = 90;          // look 90 min into the future
    req["useRealtime"]   = true;
    req["allStationsInChangingNode"] = false;
    req["version"] = 64;
    req["language"] = "de";
    String body; serializeJson(req, body);

    // HMAC-SHA1 signature of the body, base64-encoded.
    String sig = hmacSha1B64(g_config.hvv.gti_password, body);

    WiFiClientSecure& cli = Https::client();
    HTTPClient http;
    http.setTimeout(15000);
    http.setUserAgent("einkdashboard/0.1");
    if (!http.begin(cli, GTI_URL)) return false;
    http.addHeader("Content-Type",           "application/json;charset=UTF-8");
    http.addHeader("geofox-auth-type",       "HmacSHA1");
    http.addHeader("geofox-auth-user",       g_config.hvv.gti_user);
    http.addHeader("geofox-auth-signature",  sig);
    int code = http.POST(body);
    if (code != 200) {
        Serial.printf("[HVV] HTTP %d  body=%s\n", code, http.getString().c_str());
        http.end();
        return false;
    }
    String resp = http.getString();
    http.end();

    JsonDocument rd;
    DeserializationError err = deserializeJson(rd, resp);
    if (err) { Serial.printf("[HVV] parse err: %s\n", err.c_str()); return false; }
    if (String((const char*)(rd["returnCode"] | "")) != "OK") {
        Serial.printf("[HVV] returnCode != OK\n");
        return false;
    }

    // Some responses contain a "stationDirectoryEntry" with the resolved name.
    out.station_resolved = (const char*)(rd["stationDirectoryEntry"]["name"] | "");

    JsonArray deps = rd["departures"].as<JsonArray>();
    // Server-supplied current time → used to compute absolute departure
    // times locally instead of relying on the device clock.
    int srv_hour   = rd["time"]["time"]["hour"]   | -1;
    int srv_minute = rd["time"]["time"]["minute"] | -1;
    if (srv_hour < 0) {
        // Fall back to local clock if server didn't echo time
        time_t now = time(nullptr);
        struct tm tm; localtime_r(&now, &tm);
        srv_hour = tm.tm_hour; srv_minute = tm.tm_min;
    }

    for (JsonObject dep : deps) {
        HvvDeparture d;
        d.line        = (const char*)(dep["line"]["name"] | "");
        d.destination = (const char*)(dep["line"]["direction"] | dep["dir"] | "");
        const char* svc = dep["line"]["type"]["simpleType"] | "";
        const char* sub = dep["line"]["type"]["shortInfo"]  | "";
        d.type        = typeFromHvv(svc, sub);
        if (!d.type.length()) {
            // Was die Typtabelle nicht kennt, kommt aus dem Liniennamen - der
            // ist in Hamburg eindeutig. Einmal mitschreiben, damit die Tabelle
            // bei Bedarf ergaenzt werden kann.
            Serial.printf("[HVV] simpleType \"%s\" / shortInfo \"%s\" -> aus Linie \"%s\"\n",
                          svc, sub, d.line.c_str());
            d.type = typeFromLine(d.line);
        }
        int16_t off   = dep["timeOffset"] | 0;        // minutes from now (planned)
        int16_t delay_s = dep["delay"]    | 0;        // delay in seconds (real-time)
        d.delay_min   = (delay_s + 30) / 60;          // round to nearest minute
        d.minutes     = off + d.delay_min;
        // Compute the planned absolute time = srv_time + off minutes
        int total_min = srv_hour * 60 + srv_minute + off;
        int h = (total_min / 60) % 24;
        int m = total_min % 60;
        char buf[8]; snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
        d.time_hhmm = buf;
        if (d.line.length() == 0) continue;
        out.departures.push_back(d);
        if (out.departures.size() >= max) break;
    }

    // Last-update string
    time_t now = time(nullptr);
    struct tm tm; localtime_r(&now, &tm);
    char ts[8]; snprintf(ts, sizeof(ts), "%02d:%02d", tm.tm_hour, tm.tm_min);
    out.last_update = ts;
    out.valid = !out.departures.empty();
    return out.valid;
}

}  // namespace HvvProvider
