#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>

namespace Https {

// Single long-lived TLS client used for every outbound HTTPS request. Exposed
// so providers that need to drive HTTPClient themselves (Cowboy auth flow,
// HVV signed POSTs, etc.) can share the same fixed-position TLS buffers
// instead of allocating their own ~30 KB instance on every call.
WiFiClientSecure& client();

struct Response {
    int code = 0;
    String body;
    String hdr_uid;       // Cowboy / Devise-Token-Auth headers
    String hdr_access;
    String hdr_client;
    String hdr_expiry;
    String hdr_token_type;
    bool ok() const { return code >= 200 && code < 300; }
};

// Simple synchronous HTTPS request. Cert verification is intentionally
// disabled (setInsecure) — the certificate chain of api.open-meteo.com,
// api-cardata.bmwgroup.com etc. would otherwise require shipping root
// stores. Risk is acceptable for our dashboard (read-only, no auth secrets
// flow back to the device).
Response get(const String& url, const String& bearer = "");

// `body` is sent verbatim. `content_type` defaults to JSON; pass
// "application/x-www-form-urlencoded" for OAuth flows.
Response post(const String& url,
              const String& body,
              const String& content_type = "application/json",
              const String& bearer = "");

// Cowboy needs custom request with extra headers + headers in response.
Response request(const char* method,
                 const String& url,
                 const String& body,
                 const String& content_type,
                 const String& bearer,
                 bool capture_cowboy_headers);

}  // namespace Https
