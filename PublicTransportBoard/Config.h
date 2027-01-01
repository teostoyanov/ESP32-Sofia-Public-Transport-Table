#pragma once
// User settings: WiFi network and tracked lines. Saved in flash by the phone
// setup page; loaded once at boot and constant from then on (saving restarts
// the board), so reading them needs no locking.

#include <stddef.h>
#include <stdint.h>

#define MAX_ROUTES 8
#define MAX_ETAS_PER_ROUTE 3

enum VehicleKind { VEHICLE_BUS, VEHICLE_TRAM, VEHICLE_TROLLEY };

struct RouteDef {
  char routeId[16];      // route_id in the GTFS feed, often not the public number
  char stopId[16];       // stop_id this line is tracked at
  char number[8];        // what riders call it
  VehicleKind kind;
  uint32_t colorHex;     // 0xRRGGBB
  char destination[48];  // where it is heading
};

struct WifiConfig {
  char ssid[33];
  char password[64];
};

extern RouteDef g_routes[MAX_ROUTES];
extern int g_routeCount;
extern WifiConfig g_wifi;

// Loads saved settings, or the optional build-time defaults (secrets.h,
// RouteConfig.local.h) if nothing has been saved yet.
void Config_Load();

// Validates and saves settings sent by the setup page. An omitted password
// keeps the current one. Returns nullptr on success, else what is wrong.
const char *Config_Save(const char *json);

// Current settings as JSON for the setup page, without the password.
void Config_ToJson(char *buf, size_t len);
