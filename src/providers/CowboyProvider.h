#pragma once
#include <Arduino.h>

struct CowboySnapshot {
    bool valid = false;
    uint8_t state_of_charge = 0;   // %
    uint16_t range_km = 0;         // estimated from SoC × config.range_at_100_km
    uint32_t total_km = 0;
    float lat = 0, lon = 0;
    String street;
    String timestamp_str;          // when bike was last seen
};

namespace CowboyProvider {

bool fetchSnapshot(CowboySnapshot& snap);

// Force a fresh login (e.g. after credentials change in WebUI). Returns true
// if login succeeded; we don't persist the session — re-login per refresh
// keeps things stateless and avoids stale-token bugs.
bool testLogin();

}  // namespace CowboyProvider
