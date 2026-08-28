#include "HttpsHelper.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

namespace Https {

// Shared TLS client. Recreating WiFiClientSecure on every call was the main
// driver of heap fragmentation: each instance allocates ~30 KB of TLS RX/TX
// buffers + handshake scratch space, and even after `http.end()` releases the
// socket, mbedTLS leaves the heap full of small holes. Keeping one long-lived
// instance keeps those buffers in fixed positions instead of churning. Safe
// because every call site is on the main loop task (refreshData drains
// providers serially) — the AsyncWebServer test endpoints can race, but the
// risk is just a single bad request, not corruption.
static WiFiClientSecure& sharedClient() {
    static WiFiClientSecure* c = nullptr;
    if (!c) {
        c = new WiFiClientSecure();
        c->setInsecure();          // skip cert verification (see header)
        c->setTimeout(15);
        c->setHandshakeTimeout(15);
    }
    return *c;
}

WiFiClientSecure& client() {
    WiFiClientSecure& c = sharedClient();
    // Close any previous socket FIRST, then re-arm setInsecure(). stop() can
    // clear the accept-any-cert flag inside mbedTLS, so doing it in the
    // opposite order leaves the next connect() returning
    // MBEDTLS_ERR_SSL_BAD_INPUT_DATA (-0x7100). Providers must NOT call
    // stop() themselves any more — this helper does it for them.
    c.stop();
    c.setInsecure();
    return c;
}

Response request(const char* method,
                 const String& url,
                 const String& body,
                 const String& content_type,
                 const String& bearer,
                 bool capture_cowboy_headers) {
    Response r;
    // client() already does stop()+setInsecure() in the right order.
    WiFiClientSecure& client = Https::client();
    HTTPClient http;
    http.setUserAgent("einkdashboard/0.1 (ESP32-S3)");
    http.setTimeout(15000);
    if (!http.begin(client, url)) {
        r.code = -1;
        return r;
    }
    if (capture_cowboy_headers) {
        const char* hdrs[] = { "Uid", "Access-Token", "Client", "Expiry", "Token-Type" };
        http.collectHeaders(hdrs, 5);
    }
    if (bearer.length()) http.addHeader("Authorization", "Bearer " + bearer);
    if (body.length())   http.addHeader("Content-Type",  content_type);

    int code;
    if (!strcmp(method, "GET")) {
        code = http.GET();
    } else if (!strcmp(method, "POST")) {
        code = http.POST(body);
    } else if (!strcmp(method, "PUT")) {
        code = http.PUT(body);
    } else {
        code = http.sendRequest(method, body);
    }
    r.code = code;
    if (code > 0) {
        r.body = http.getString();
        if (capture_cowboy_headers) {
            r.hdr_uid        = http.header("Uid");
            r.hdr_access     = http.header("Access-Token");
            r.hdr_client     = http.header("Client");
            r.hdr_expiry     = http.header("Expiry");
            r.hdr_token_type = http.header("Token-Type");
        }
    }
    http.end();
    return r;
}

Response get(const String& url, const String& bearer) {
    return request("GET", url, "", "application/json", bearer, false);
}
Response post(const String& url, const String& body, const String& ct, const String& bearer) {
    return request("POST", url, body, ct, bearer, false);
}

}  // namespace Https
