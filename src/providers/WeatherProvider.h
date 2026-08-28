#pragma once
#include <Arduino.h>

struct WeatherSnapshot {
    bool valid = false;
    float temperature_c = 0;
    float wind_kmh = 0;
    uint16_t wind_dir_deg = 0;
    uint8_t weather_code = 0;     // WMO: 0 clear, 1 mostly clear, 2 partly cloudy, 3 overcast, ...
    float max_today = 0;
    float min_today = 0;
    float max_tomorrow = 0;
    float min_tomorrow = 0;
    uint8_t code_tomorrow = 0;
    bool is_day = true;
};

namespace WeatherProvider {

bool fetchSnapshot(WeatherSnapshot& snap);
const char* describeCode(uint8_t wmo);

}  // namespace WeatherProvider
