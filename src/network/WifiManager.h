#pragma once
#include <Arduino.h>

namespace WifiManager {

enum class State { Booting, AP, STA, Failed };

// Try to connect to the configured SSID. If none configured (or connect
// fails after timeout), drop into AP-mode for onboarding.
//
//   AP SSID:     "ulanzi-setup"
//   AP password: open (no password — short-lived, captive-portal use only)
//   AP IP:       192.168.4.1
//
void begin();

// Call from loop() to keep WiFi alive / handle reconnect.
void loop();

State state();
String currentIp();

}  // namespace WifiManager
