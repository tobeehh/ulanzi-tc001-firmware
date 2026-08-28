#include "Config.h"
#include <LittleFS.h>

AppConfig g_config;

static constexpr const char* CFG_PATH = "/config.json";

void AppConfig::toJson(JsonObject& out) const {
    out["wifi_ssid"]     = wifi_ssid;
    out["wifi_password"] = wifi_password;
    out["hostname"]      = hostname;

    JsonObject c = out["cowboy"].to<JsonObject>();
    c["email"]             = cowboy.email;
    c["password"]          = cowboy.password;
    c["range_at_100_km"]   = cowboy.range_at_100_km;

    JsonObject w = out["weather"].to<JsonObject>();
    w["lat"]  = weather.lat;
    w["lon"]  = weather.lon;
    w["name"] = weather.name;

    JsonObject h = out["hvv"].to<JsonObject>();
    h["gti_user"]     = hvv.gti_user;
    h["gti_password"] = hvv.gti_password;
    JsonArray st = h["stations"].to<JsonArray>();
    for (const auto& s : hvv.stations) {
        JsonObject o = st.add<JsonObject>();
        o["station_id"]     = s.station_id;
        o["display_name"]   = s.display_name;
        o["max_departures"] = s.max_departures;
    }

    JsonObject p = out["panel"].to<JsonObject>();
    p["brightness"]      = brightness;
    p["min_brightness"]  = min_brightness;
    p["auto_brightness"] = auto_brightness;
    p["ldr_gamma"]       = ldr_gamma;
    p["ldr_scale"]       = ldr_scale;
    p["app_seconds"]     = app_seconds;
    p["auto_rotate"]     = auto_rotate;

    JsonObject wa = out["waste"].to<JsonObject>();
    wa["hn_id"]        = waste.hn_id;
    wa["address_hint"] = waste.address_hint;
    wa["max_entries"]  = waste.max_entries;

    JsonObject fu = out["fuel"].to<JsonObject>();
    fu["api_key"]      = fuel.api_key;
    fu["lat"]          = fuel.lat;
    fu["lon"]          = fuel.lon;
    fu["radius_km"]    = fuel.radius_km;
    fu["fuel_type"]    = fuel.fuel_type;
    fu["max_stations"] = fuel.max_stations;

    JsonObject pe = out["pegel"].to<JsonObject>();
    JsonArray pu = pe["station_uuids"].to<JsonArray>();
    for (const auto& u : pegel.station_uuids) pu.add(u);
    JsonArray pn = pe["station_names"].to<JsonArray>();
    for (const auto& n : pegel.station_names) pn.add(n);

    JsonObject po = out["pollen"].to<JsonObject>();
    po["partregion_id"] = pollen.partregion_id;
    po["region_name"]   = pollen.region_name;

    JsonArray off = out["apps_off"].to<JsonArray>();
    for (const auto& n : apps_off) off.add(n);

    JsonObject sn = out["sensors"].to<JsonObject>();
    sn["battery_ratio"] = sensors.battery_ratio;
    sn["temp_offset"]   = sensors.temp_offset;
    sn["hum_offset"]    = sensors.hum_offset;
}

void AppConfig::setAppEnabled(const char* name, bool on) {
    for (size_t i = 0; i < apps_off.size(); i++) {
        if (apps_off[i] == name) {
            if (on) apps_off.erase(apps_off.begin() + i);
            return;
        }
    }
    if (!on) apps_off.push_back(name);
}

void AppConfig::fromJson(const JsonObject& in) {
    if (in["wifi_ssid"].is<const char*>())     wifi_ssid     = in["wifi_ssid"].as<const char*>();
    if (in["wifi_password"].is<const char*>()) wifi_password = in["wifi_password"].as<const char*>();
    if (in["hostname"].is<const char*>())      hostname      = in["hostname"].as<const char*>();

    JsonObjectConst c = in["cowboy"];
    if (!c.isNull()) {
        if (c["email"].is<const char*>())    cowboy.email    = c["email"].as<const char*>();
        if (c["password"].is<const char*>()) cowboy.password = c["password"].as<const char*>();
        cowboy.range_at_100_km = c["range_at_100_km"] | cowboy.range_at_100_km;
    }

    JsonObjectConst w = in["weather"];
    if (!w.isNull()) {
        weather.lat = w["lat"] | weather.lat;
        weather.lon = w["lon"] | weather.lon;
        if (w["name"].is<const char*>()) weather.name = w["name"].as<const char*>();
    }

    JsonObjectConst h = in["hvv"];
    if (!h.isNull()) {
        if (h["gti_user"].is<const char*>())     hvv.gti_user     = h["gti_user"].as<const char*>();
        if (h["gti_password"].is<const char*>()) hvv.gti_password = h["gti_password"].as<const char*>();
        JsonArrayConst st = h["stations"];
        if (!st.isNull()) {
            hvv.stations.clear();
            for (JsonObjectConst o : st) {
                HvvCfg::Station s;
                if (o["station_id"].is<const char*>())   s.station_id   = o["station_id"].as<const char*>();
                if (o["display_name"].is<const char*>()) s.display_name = o["display_name"].as<const char*>();
                s.max_departures = o["max_departures"] | 5;
                hvv.stations.push_back(s);
            }
        }
    }

    JsonObjectConst p = in["panel"];
    if (!p.isNull()) {
        brightness      = p["brightness"]      | brightness;
        min_brightness  = p["min_brightness"]  | min_brightness;
        auto_brightness = p["auto_brightness"] | auto_brightness;
        ldr_gamma       = p["ldr_gamma"]       | ldr_gamma;
        ldr_scale       = p["ldr_scale"]       | ldr_scale;
        app_seconds     = p["app_seconds"]     | app_seconds;
        auto_rotate     = p["auto_rotate"]     | auto_rotate;
    }

    JsonObjectConst wa = in["waste"];
    if (!wa.isNull()) {
        if (wa["hn_id"].is<const char*>())        waste.hn_id        = wa["hn_id"].as<const char*>();
        if (wa["address_hint"].is<const char*>()) waste.address_hint = wa["address_hint"].as<const char*>();
        waste.max_entries = wa["max_entries"] | waste.max_entries;
    }

    JsonObjectConst fu = in["fuel"];
    if (!fu.isNull()) {
        if (fu["api_key"].is<const char*>())   fuel.api_key   = fu["api_key"].as<const char*>();
        if (fu["fuel_type"].is<const char*>()) fuel.fuel_type = fu["fuel_type"].as<const char*>();
        fuel.lat          = fu["lat"]          | fuel.lat;
        fuel.lon          = fu["lon"]          | fuel.lon;
        fuel.radius_km    = fu["radius_km"]    | fuel.radius_km;
        fuel.max_stations = fu["max_stations"] | fuel.max_stations;
    }

    JsonObjectConst pe = in["pegel"];
    if (!pe.isNull()) {
        JsonArrayConst pu = pe["station_uuids"], pn = pe["station_names"];
        if (!pu.isNull()) {
            pegel.station_uuids.clear();
            for (JsonVariantConst v : pu) if (v.is<const char*>()) pegel.station_uuids.push_back(v.as<const char*>());
        }
        if (!pn.isNull()) {
            pegel.station_names.clear();
            for (JsonVariantConst v : pn) if (v.is<const char*>()) pegel.station_names.push_back(v.as<const char*>());
        }
    }

    JsonObjectConst po = in["pollen"];
    if (!po.isNull()) {
        pollen.partregion_id = po["partregion_id"] | pollen.partregion_id;
        if (po["region_name"].is<const char*>()) pollen.region_name = po["region_name"].as<const char*>();
    }

    JsonArrayConst off = in["apps_off"];
    if (!off.isNull()) {
        apps_off.clear();
        for (JsonVariantConst v : off)
            if (v.is<const char*>()) apps_off.push_back(v.as<const char*>());
    }

    JsonObjectConst sn = in["sensors"];
    if (!sn.isNull()) {
        sensors.battery_ratio = sn["battery_ratio"] | sensors.battery_ratio;
        sensors.temp_offset   = sn["temp_offset"]   | sensors.temp_offset;
        sensors.hum_offset    = sn["hum_offset"]    | sensors.hum_offset;
    }
}

bool AppConfig::load() {
    File f = LittleFS.open(CFG_PATH, "r");
    if (!f) return false;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("[Cfg] parse error: %s\n", err.c_str());
        return false;
    }
    JsonObject root = doc.as<JsonObject>();
    fromJson(root);
    return true;
}

bool AppConfig::save() const {
    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();
    toJson(root);
    // atomar: erst temporaer schreiben, dann umbenennen
    File f = LittleFS.open("/config.tmp", "w");
    if (!f) return false;
    bool ok = serializeJson(doc, f) > 0;
    f.close();
    if (!ok) return false;
    LittleFS.remove(CFG_PATH);
    return LittleFS.rename("/config.tmp", CFG_PATH);
}
