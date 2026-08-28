#pragma once
#include <Arduino.h>

namespace Geocoder {

// Reverse-geocode (lat, lon) to a human-readable street label such as
// "Winterhuder Marktplatz 6". Uses OpenStreetMap Nominatim — please respect
// the usage policy: max 1 req/s, include a real User-Agent.
//
// Returns empty string on error or rate limit.
String reverseStreet(float lat, float lon);

}
