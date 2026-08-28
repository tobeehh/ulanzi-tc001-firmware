#pragma once
#include <Arduino.h>
#include <vector>

struct HvvDeparture {
    String line;          // "S1", "U2", "M5", "600", "RE1"
    String type;          // "S", "U", "M", "B", "R", "I"
    String destination;
    int16_t minutes;      // minutes until departure (negative = past) — for warn-highlight
    String time_hhmm;     // absolute scheduled departure time "HH:MM"
    int16_t delay_min;    // delay in minutes (0 = on time, positive = late)
};

struct HvvSnapshot {
    bool valid = false;
    String station_id;
    String station_name;   // user-supplied display name
    String station_resolved;  // name from API (if better than display_name)
    std::vector<HvvDeparture> departures;
    String last_update;
};

namespace HvvProvider {

bool fetchDepartures(const String& station_id, uint8_t max,
                     const String& display_name, HvvSnapshot& out);

}
