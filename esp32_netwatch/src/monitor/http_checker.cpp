#include "http_checker.h"

#include "../core/watchdog.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <string.h>

namespace netwatch {
namespace monitor {

namespace {

bool isHttpsUrl(const char* url) {
  return url != nullptr && strncmp(url, "https://", 8) == 0;
}

bool isHttpUrl(const char* url) {
  return url != nullptr && strncmp(url, "http://", 7) == 0;
}

const char* mapHttpClientError(int code) {
  switch (code) {
    case HTTPC_ERROR_CONNECTION_REFUSED:
      return "connection_refused";
    case HTTPC_ERROR_SEND_HEADER_FAILED:
      return "send_header_failed";
    case HTTPC_ERROR_SEND_PAYLOAD_FAILED:
      return "send_payload_failed";
    case HTTPC_ERROR_NOT_CONNECTED:
      return "not_connected";
    case HTTPC_ERROR_CONNECTION_LOST:
      return "connection_lost";
    case HTTPC_ERROR_NO_STREAM:
      return "no_stream";
    case HTTPC_ERROR_NO_HTTP_SERVER:
      return "no_http_server";
    case HTTPC_ERROR_TOO_LESS_RAM:
      return "low_ram";
    case HTTPC_ERROR_ENCODING:
      return "encoding_error";
    case HTTPC_ERROR_STREAM_WRITE:
      return "stream_write_failed";
    case HTTPC_ERROR_READ_TIMEOUT:
      return "read_timeout";
    default:
      return "http_client_error";
  }
}

void configureHttpClient(HTTPClient& http, uint32_t timeoutMs) {
  const uint32_t effectiveTimeoutMs = (timeoutMs > 0) ? timeoutMs : 5000;
  http.setConnectTimeout(static_cast<int32_t>(effectiveTimeoutMs));
  http.setTimeout(static_cast<uint16_t>(effectiveTimeoutMs > 65535UL ? 65535UL : effectiveTimeoutMs));
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("esp32-netwatch/0.1.0");
}

}  // namespace

ProbeResult probeHttpTarget(const TargetConfig& target, uint32_t timeoutMs) {
  ProbeResult result = {false, 0, 0, nullptr};

  if (target.url == nullptr || target.url[0] == '\0') {
    result.errorReason = "empty_url";
    return result;
  }

  const bool useHttps = isHttpsUrl(target.url);
  if (!useHttps && !isHttpUrl(target.url)) {
    result.errorReason = "unsupported_scheme";
    return result;
  }

  watchdog::feed();
  const uint32_t startMs = millis();

  bool begun = false;

  if (useHttps) {
    WiFiClientSecure secureClient;
    // v0.1.0: skips root CA bundle verification to keep flash/RAM usage minimal.
    secureClient.setInsecure();

    // Declare HTTPClient after secureClient so ~HTTPClient() runs before ~WiFiClientSecure().
    HTTPClient http;
    begun = http.begin(secureClient, target.url);
    if (begun) {
      configureHttpClient(http, timeoutMs);
      result.httpStatus = http.GET();
      http.end();
    } else {
      result.errorReason = "begin_failed";
    }
  } else {
    WiFiClient plainClient;

    // Declare HTTPClient after plainClient so ~HTTPClient() runs before ~WiFiClient().
    HTTPClient http;
    begun = http.begin(plainClient, target.url);
    if (begun) {
      configureHttpClient(http, timeoutMs);
      result.httpStatus = http.GET();
      http.end();
    } else {
      result.errorReason = "begin_failed";
    }
  }

  result.latencyMs = millis() - startMs;
  watchdog::feed();

  if (!begun) {
    return result;
  }

  if (result.httpStatus <= 0) {
    result.passed = false;
    result.errorReason = mapHttpClientError(result.httpStatus);
    return result;
  }

  result.passed = (result.httpStatus == static_cast<int>(target.expectedStatus));
  if (!result.passed) {
    result.errorReason = "unexpected_status";
  }

  return result;
}

}  // namespace monitor
}  // namespace netwatch
