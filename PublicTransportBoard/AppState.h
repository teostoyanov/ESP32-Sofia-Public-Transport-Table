#pragma once
// Shared state between the background network task and the LVGL UI task.
// Guarded by AppState_Lock()/AppState_Unlock() (see AppState.cpp).

#include <stdint.h>
#include "Config.h"

#define MAX_WEATHER_HOURS 12
#define MAX_WEATHER_DAYS 7

struct RouteArrivals {
  int64_t etaEpoch[MAX_ETAS_PER_ROUTE]; // sorted ascending, soonest first
  uint8_t count;
};

struct WeatherHour {
  int64_t time; // epoch of the start of the hour
  float temp;
  uint8_t rainChance; // %
  uint8_t code;       // WMO weather code
  bool isDay;
};

struct WeatherDay {
  int64_t time; // epoch of local midnight
  int64_t sunrise, sunset;
  float high, low;
  uint8_t rainChance; // %
  uint8_t code;       // WMO weather code
};

struct WeatherState {
  bool valid; // false until the first successful fetch
  int64_t updatedAt;
  float temp, feelsLike, windKmh;
  uint8_t humidity, code;
  bool isDay;
  uint8_t hourCount, dayCount;
  WeatherHour hours[MAX_WEATHER_HOURS]; // starts at the current hour
  WeatherDay days[MAX_WEATHER_DAYS];    // starts at today
};

enum SetupMode { SETUP_OFF, SETUP_LAN, SETUP_HOTSPOT, SETUP_SAVED };

struct SetupState {
  SetupMode mode;
  char url[32];         // the setup page, reachable while mode is LAN or HOTSPOT
  char hotspotPass[12]; // HOTSPOT only
  bool phoneJoined;     // HOTSPOT only
};

struct AppState {
  RouteArrivals routes[MAX_ROUTES];
  uint32_t consecutiveFailures; // resets to 0 on any successful transit fetch
  bool everSucceeded;
  bool wifiConnected;
  bool hasWifiConfig;
  SetupState setup;
  WeatherState weather;
};

extern AppState g_appState;

void AppState_Init();
void AppState_Lock();
void AppState_Unlock();

// True once 3 consecutive transit polls have failed (~45-60s with no successful
// fetch). Below this threshold, stale arrival data is still shown (it's probably
// close enough to correct); above it, arrivals are blanked since the vehicle
// may have already come and gone.
bool AppState_IsDataStale(const AppState &snapshot);
