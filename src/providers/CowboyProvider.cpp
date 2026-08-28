#include "CowboyProvider.h"
#include "HttpsHelper.h"
#include "Geocoder.h"
#include "../config/Config.h"
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

namespace CowboyProvider {

// Endpoint base used by the official Cowboy app (reverse-engineered).
static const char* BASE = "https://app-api.cowboy.bike";
// Static app-identification header that the iOS/Android app sends with
// every request. Without it the backend rejects calls with "App Token is
// not valid". Extracted from the cowboybike Python community library.
static const char* COWBOY_APP_TOKEN = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9";

struct Session {
    String uid;
    String access;
    String client;
    String expiry;
    String token_type;
    String body;        // raw JSON body of /auth/sign_in (has user+bike payload)
    bool ok() const { return access.length() && uid.length(); }
};

static bool login(Session& s) {
    if (g_config.cowboy.email.length() == 0) return false;
    JsonDocument body;
    body["email"]    = g_config.cowboy.email;
    body["password"] = g_config.cowboy.password;
    String b; serializeJson(body, b);
    // `/auth` is the Devise sign-UP endpoint (would try to create a user);
    // login is `/auth/sign_in`. The 3 auth response headers (uid,
    // access-token, client) are returned by sign_in.
    // Direct HTTPClient call so we can include the static X-Cowboy-App-Token
    // and Client-Type headers that the official app sends. Without them the
    // backend returns `app_token`/`App Token is not valid`.
    // Share the static TLS client so we don't allocate a 30 KB mbedTLS
    // context per call — see HttpsHelper.cpp for the heap-fragmentation
    // background.
    WiFiClientSecure& cli = Https::client();
    HTTPClient http;
    http.setTimeout(15000);
    http.setUserAgent("einkdashboard/0.1");
    if (!http.begin(cli, String(BASE) + "/auth/sign_in")) return false;
    http.addHeader("Content-Type", "application/json;charset=utf-8");
    http.addHeader("X-Cowboy-App-Token", COWBOY_APP_TOKEN);
    http.addHeader("Client",      "Android-App");
    http.addHeader("Client-Type", "Android-App");
    const char* collect[] = { "Uid", "Access-Token", "Client", "Expiry", "Token-Type" };
    http.collectHeaders(collect, 5);
    Https::Response r;
    r.code = http.POST(b);
    if (r.code > 0) {
        r.body         = http.getString();
        r.hdr_uid      = http.header("Uid");
        r.hdr_access   = http.header("Access-Token");
        r.hdr_client   = http.header("Client");
        r.hdr_expiry   = http.header("Expiry");
        r.hdr_token_type = http.header("Token-Type");
    }
    http.end();
    if (!r.ok()) {
        Serial.printf("[Cowboy] login HTTP %d\n", r.code);
        return false;
    }
    s.uid        = r.hdr_uid;
    s.access     = r.hdr_access;
    s.client     = r.hdr_client;
    s.expiry     = r.hdr_expiry;
    s.token_type = r.hdr_token_type;
    s.body       = r.body;
    Serial.printf("[Cowboy] login OK; uid=%u at=%u client=%u expiry=%u tt=%u\n",
                  (unsigned)s.uid.length(),
                  (unsigned)s.access.length(),
                  (unsigned)s.client.length(),
                  (unsigned)s.expiry.length(),
                  (unsigned)s.token_type.length());
    return s.ok();
}

static Https::Response authed_get(const Session& s, const String& path) {
    String url = String(BASE) + path;
    // We need to add 3 custom headers (uid, access-token, client). Our
    // helper handles bearer but not arbitrary headers — small custom client:
    // Share the static TLS client so we don't allocate a 30 KB mbedTLS
    // context per call — see HttpsHelper.cpp for the heap-fragmentation
    // background.
    WiFiClientSecure& cli = Https::client();
    HTTPClient http;
    http.setTimeout(15000);
    http.setUserAgent("einkdashboard/0.1");
    http.begin(cli, url);
    http.addHeader("Content-Type", "application/json;charset=utf-8");
    http.addHeader("X-Cowboy-App-Token", COWBOY_APP_TOKEN);
    http.addHeader("Client-Type", "Android-App");
    // Note: the Python community lib hard-codes Client: "Android-App" on
    // every request, ignoring the session Client from sign_in. We follow
    // that pattern — sending the auth Client breaks the call.
    http.addHeader("Client",       "Android-App");
    http.addHeader("Uid",          s.uid);
    http.addHeader("Access-Token", s.access);
    if (s.expiry.length())     http.addHeader("Expiry",     s.expiry);
    if (s.token_type.length()) http.addHeader("Token-Type", s.token_type);
    // Bonus: also send Authorization: Bearer — some Devise installs accept it
    http.addHeader("Authorization", String("Bearer ") + s.access);
    Https::Response r;
    r.code = http.GET();
    if (r.code > 0) r.body = http.getString();
    Serial.printf("[Cowboy] %s HTTP %d body=%s\n",
                  path.c_str(), r.code, r.body.substring(0, 200).c_str());
    http.end();
    return r;
}

bool testLogin() {
    Session s;
    return login(s);
}

bool fetchSnapshot(CowboySnapshot& snap) {
    snap.valid = false;
    Session s;
    // The /auth/sign_in response body itself contains the full user + bike
    // payload (data.bike.* with battery_state_of_charge, autonomy, position,
    // total_distance, etc.). No follow-up /users/me or /bikes/{id} call needed
    // — and /users/me has been broken / requires a different auth scheme.
    if (!login(s)) return false;
    JsonDocument doc;
    if (deserializeJson(doc, s.body)) {
        Serial.println(F("[Cowboy] sign_in body parse err"));
        return false;
    }
    JsonObjectConst bike = doc["data"]["bike"];
    if (bike.isNull()) {
        Serial.println(F("[Cowboy] sign_in has no bike data"));
        return false;
    }
    snap.state_of_charge = (uint8_t)(bike["battery_state_of_charge"] | 0);
    // Cowboy app's "Reichweite" comes from `autonomies[<last_ride_mode>]
    // .full_battery_range` × SoC / 100. The top-level `autonomy` field is
    // just the bike's marketing max (e.g. 70 km), unrelated to the actual
    // calibrated estimate for the rider's current mode (adaptive_eu was
    // 63.27 km in our case → 71 % × 63.27 ≈ 45 km, matching the app).
    const char* current_mode = bike["last_ride_mode"] | "";
    float mode_range_km = 0.0f;
    for (JsonObjectConst e : bike["autonomies"].as<JsonArrayConst>()) {
        const char* m = e["ride_mode"] | "";
        if (current_mode[0] && strcmp(m, current_mode) == 0) {
            mode_range_km = e["full_battery_range"] | 0.0f;
            break;
        }
    }
    float autonomy_km;
    if (mode_range_km > 0.0f) {
        autonomy_km = mode_range_km * snap.state_of_charge / 100.0f;
    } else {
        // Defensive fallback: no matching mode (account configured for a
        // ride mode the API didn't return) → fall back to bike-spec max.
        const float bike_max_range = bike["autonomy"] | 70.0f;
        autonomy_km = bike_max_range * snap.state_of_charge / 100.0f;
    }
    snap.range_km = (uint16_t)(autonomy_km + 0.5f);  // round-to-nearest
    snap.total_km = (uint32_t)(bike["total_distance"] | 0.0f);
    // Dump every top-level bike key so we can see the real field name on
    // first run with this firmware.
    Serial.printf("[Cowboy] soc=%u%% mode=%s mode_full=%.1fkm range=%.1fkm total=%lu\n",
                  snap.state_of_charge, current_mode, mode_range_km, autonomy_km,
                  (unsigned long)snap.total_km);
    Serial.print(F("[Cowboy] bike keys:"));
    for (auto kv : bike) Serial.printf(" %s", kv.key().c_str());
    Serial.println();
    // App shows ~5 km less than our SoC×max formula — Cowboy ships a real
    // predicted range under `autonomies` (per-ride-mode) and signals which
    // entry to use via `last_ride_mode`. Dump both so we can see the actual
    // shape and pick the matching field below.
    Serial.printf("[Cowboy] last_ride_mode=%s\n",
                  (const char*)(bike["last_ride_mode"] | "?"));
    Serial.print(F("[Cowboy] autonomies="));
    serializeJson(bike["autonomies"], Serial);
    Serial.println();
    snap.lat             = bike["position"]["latitude"]  | 0.0f;
    snap.lon             = bike["position"]["longitude"] | 0.0f;

    // Timestamp from bike `seen_at` (last contact with backend)
    const char* ts = bike["seen_at"] | "";
    if (ts && *ts && strlen(ts) >= 16) {
        char b[24];
        snprintf(b, sizeof(b), "%c%c.%c%c. \xC2\xB7 %c%c:%c%c",
                 ts[8], ts[9], ts[5], ts[6], ts[11], ts[12], ts[14], ts[15]);
        snap.timestamp_str = b;
    }

    if (snap.lat != 0 && snap.lon != 0)
        snap.street = Geocoder::reverseStreet(snap.lat, snap.lon);

    snap.valid = snap.state_of_charge > 0;
    return snap.valid;
}

}  // namespace CowboyProvider
