#include "Geocoder.h"
#include "HttpsHelper.h"
#include <ArduinoJson.h>

namespace Geocoder {

String reverseStreet(float lat, float lon) {
    char buf[160];
    snprintf(buf, sizeof(buf),
             "https://nominatim.openstreetmap.org/reverse?lat=%.5f&lon=%.5f&format=json&accept-language=de&zoom=18",
             lat, lon);
    Https::Response r = Https::get(buf);
    if (!r.ok()) { Serial.printf("[Geo] HTTP %d\n", r.code); return ""; }
    JsonDocument doc;
    if (deserializeJson(doc, r.body)) return "";
    const char* road  = doc["address"]["road"]         | "";
    const char* num   = doc["address"]["house_number"] | "";
    if (!road[0]) return "";
    String out(road);
    if (num[0]) { out += " "; out += num; }
    return out;
}

}
