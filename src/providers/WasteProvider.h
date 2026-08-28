#pragma once
#include <Arduino.h>
#include <vector>

enum class WasteKind : uint8_t {
    Unknown   = 0,
    Restmuell = 1,  // schwarz
    Bio       = 2,  // grün
    Wertstoff = 3,  // gelb
    Papier    = 4,  // blau (some addresses include this)
};

struct WastePickup {
    String date_str;     // "Di 16.06."
    int16_t days_until;  // 0 = heute, 1 = morgen, ...
    WasteKind kind;
    String summary;      // original ICS SUMMARY
};

struct WasteSnapshot {
    bool valid = false;
    std::vector<WastePickup> pickups;
    String last_update;  // HH:MM
};

namespace WasteProvider {

bool fetchHamburg(WasteSnapshot& out);

}
