// Copy this file to config.h and fill it in. config.h is git-ignored, so your
// passwords and pairing code never reach GitHub.
#pragma once

// 2.4 GHz networks only - the ESP32 cannot see 5 GHz. List as many as you like;
// it tries them in order, so you can keep home WiFi AND a phone hotspot.
struct WifiNetwork { const char* ssid; const char* password; };
WifiNetwork WIFI_NETWORKS[] = {
  { "home-wifi-name", "home-wifi-password" },
  { "phone-hotspot-name", "hotspot-password" },
};
const int WIFI_COUNT = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);

// Bubbles Studio: your own Supabase project (see studio/README) and the secret
// pairing code you also type into the web app. Leave DEVICE_CODE empty to turn
// the WiFi pet updates off.
const char* STUDIO_URL = "https://YOUR-PROJECT.supabase.co";
const char* STUDIO_KEY = "YOUR-PUBLIC-ANON-KEY";
const char* DEVICE_CODE = "";
