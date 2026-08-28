#pragma once
#include <Arduino.h>
#include <vector>

struct PegelReading {
    String station_name;
    String station_uuid;
    int16_t cm = 0;          // current cm above PNP
    int16_t delta_2h = 0;    // change vs 2 h ago
    String last_ts;          // HH:MM of last reading
    enum class State { Unknown, Normal, Erhoeht, Sturmflut, SchwerSturmflut };
    State state = State::Unknown;
    bool valid = false;
};

struct PegelSnapshot {
    bool valid = false;
    std::vector<PegelReading> readings;
    String last_update;
};

namespace PegelProvider {
bool fetchAll(PegelSnapshot& out);
const char* stateName(PegelReading::State s);
}
