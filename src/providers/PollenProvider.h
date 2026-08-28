#pragma once
#include <Arduino.h>
#include <vector>

struct PollenEntry {
    String name;                 // "Gräser", "Birke", "Beifuß", ...
    uint8_t today_level = 0;     // numeric, 0..6 mapped from DWD IDs (1..7)
    uint8_t tomorrow_level = 0;
};

struct PollenSnapshot {
    bool valid = false;
    String region_name;
    String last_update;
    std::vector<PollenEntry> entries;
};

namespace PollenProvider {
bool fetch(PollenSnapshot& out);

// DWD legend mapping. id1=0 "keine", id2=0-1, id3=1, id4=1-2, id5=2, id6=2-3, id7=3
// We map to a numeric 0..6 score for visual display.
uint8_t parseLevel(const char* s);
const char* describe(uint8_t level);
}
