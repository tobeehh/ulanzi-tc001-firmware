#include "WasteProvider.h"
#include "HttpsHelper.h"
#include "../config/Config.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

namespace WasteProvider {

static WasteKind classify(const String& summary) {
    if (summary.indexOf("Rest")       >= 0) return WasteKind::Restmuell;
    if (summary.indexOf("Bio")        >= 0) return WasteKind::Bio;
    if (summary.indexOf("Wertstoff")  >= 0 ||
        summary.indexOf("gelbe")      >= 0) return WasteKind::Wertstoff;
    if (summary.indexOf("Papier")     >= 0) return WasteKind::Papier;
    return WasteKind::Unknown;
}

static int daysBetween(const struct tm& a, const struct tm& b) {
    // a,b are local time. We use mktime so DST is handled.
    struct tm A = a, B = b;
    time_t ta = mktime(&A);
    time_t tb = mktime(&B);
    return (int)((tb - ta) / 86400);
}

bool fetchHamburg(WasteSnapshot& out) {
    out.valid = false;
    out.pickups.clear();
    if (g_config.waste.hn_id.length() == 0) return false;

    String url = "https://backend.stadtreinigung.hamburg/kalender/abholtermine.ics?hnIds=" +
                 g_config.waste.hn_id;
    WiFiClientSecure& cli = Https::client();
    HTTPClient http;
    http.setTimeout(15000);
    http.setUserAgent("einkdashboard/0.1");
    if (!http.begin(cli, url)) return false;
    int code = http.GET();
    if (code != 200) {
        Serial.printf("[Waste] HTTP %d\n", code);
        http.end();
        return false;
    }
    // Read the whole ICS into a String (~30 KB) — streaming over TLS is
    // notoriously flaky on ESP32 (readStringUntil can hang once the server
    // half-closes). String is fine RAM-wise on the S3.
    String body = http.getString();
    http.end();
    Serial.printf("[Waste] downloaded %u bytes\n", (unsigned)body.length());
    if (body.length() == 0) return false;

    // Parse ICS line by line. We only care about VEVENT's SUMMARY + DTSTART.
    bool   in_event = false;
    String cur_summary;
    String cur_dtstart;   // "YYYYMMDD"

    // Local today
    time_t now_ts = time(nullptr);
    struct tm today_tm; localtime_r(&now_ts, &today_tm);
    today_tm.tm_hour = 0; today_tm.tm_min = 0; today_tm.tm_sec = 0;

    const char* dow[] = { "So","Mo","Di","Mi","Do","Fr","Sa" };

    size_t pos = 0;
    while (pos < body.length()) {
        int nl = body.indexOf('\n', pos);
        String line = (nl < 0) ? body.substring(pos) : body.substring(pos, nl);
        pos = (nl < 0) ? body.length() : (size_t)(nl + 1);
        if (line.endsWith("\r")) line.remove(line.length() - 1);
        if (line.length() == 0) continue;

        if (line == "BEGIN:VEVENT") {
            in_event = true; cur_summary = ""; cur_dtstart = "";
            continue;
        }
        if (line == "END:VEVENT") {
            if (cur_dtstart.length() >= 8) {
                int y = cur_dtstart.substring(0,4).toInt();
                int mo = cur_dtstart.substring(4,6).toInt();
                int da = cur_dtstart.substring(6,8).toInt();
                struct tm pt = {};
                pt.tm_year = y - 1900; pt.tm_mon = mo - 1; pt.tm_mday = da;
                int delta = daysBetween(today_tm, pt);
                if (delta >= 0) {
                    WastePickup p;
                    pt.tm_hour = 0; pt.tm_min = 0; pt.tm_sec = 0;
                    time_t t = mktime(&pt);
                    struct tm pt2; localtime_r(&t, &pt2);
                    char buf[16];
                    snprintf(buf, sizeof(buf), "%s %02d.%02d.", dow[pt2.tm_wday], da, mo);
                    p.date_str = buf;
                    p.days_until = (int16_t)delta;
                    p.kind = classify(cur_summary);
                    p.summary = cur_summary;
                    out.pickups.push_back(p);
                }
            }
            in_event = false;
            continue;
        }
        if (!in_event) continue;

        if (line.startsWith("SUMMARY:")) {
            cur_summary = line.substring(8);
        } else if (line.startsWith("DTSTART")) {
            // formats:  DTSTART:20260616  |  DTSTART;VALUE=DATE:20260616
            int colon = line.indexOf(':');
            if (colon > 0) cur_dtstart = line.substring(colon + 1);
            // Some implementations have "20260616T080000Z" — keep first 8 digits
            if (cur_dtstart.length() >= 8) cur_dtstart = cur_dtstart.substring(0, 8);
        }
    }

    // ICS comes already in date order from SRH, but sort defensively:
    std::sort(out.pickups.begin(), out.pickups.end(),
              [](const WastePickup& a, const WastePickup& b){
                  return a.days_until < b.days_until;
              });

    if (out.pickups.size() > g_config.waste.max_entries)
        out.pickups.resize(g_config.waste.max_entries);

    time_t nowL = time(nullptr);
    struct tm tmL; localtime_r(&nowL, &tmL);
    char ts[8]; snprintf(ts, sizeof(ts), "%02d:%02d", tmL.tm_hour, tmL.tm_min);
    out.last_update = ts;

    out.valid = !out.pickups.empty();
    return out.valid;
}

}  // namespace WasteProvider
