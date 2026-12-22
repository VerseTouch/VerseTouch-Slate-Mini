#pragma once

// Copy to secrets.h, then replace the placeholders with YOUR details.
// Never publish secrets.h.
static const char WIFI_SSID[] = "YOUR_WIFI_SSID";
static const char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
static const char ADMIN_PASSWORD[] = "YOUR_UNIQUE_12_CHAR_OR_LONGER_PASSWORD";

// Paste a trusted PEM ROOT CA for api.open-meteo.com between the delimiters.
// An empty value disables weather requests; never bypass TLS verification.
static const char WEATHER_ROOT_CA[] = R"PEM()PEM";
