#include "Config.h"

#include <ArduinoJson.h>
#include <Preferences.h>
#include <string.h>

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#if __has_include("RouteConfig.local.h")
#include "RouteConfig.local.h"
#define HAS_DEFAULT_ROUTES
#endif

RouteDef g_routes[MAX_ROUTES];
int g_routeCount = 0;
WifiConfig g_wifi;

struct Settings {
  WifiConfig wifi;
  RouteDef routes[MAX_ROUTES];
  int routeCount;
};

// Copies a JSON string, refusing anything missing, empty or too long.
static bool copyText(JsonVariantConst v, char *dst, size_t cap) {
  const char *s = v.as<const char *>();
  if (!s || !*s || strlen(s) >= cap) return false;
  strcpy(dst, s);
  return true;
}

static const char *parse(JsonDocument &doc, Settings &out) {
  if (!copyText(doc["ssid"], out.wifi.ssid, sizeof(out.wifi.ssid))) return "Choose a WiFi network";
  const char *pass = doc["password"] | "";
  size_t passLen = strlen(pass);
  if (passLen != 0 && (passLen < 8 || passLen > 63)) return "WiFi passwords have 8 to 63 characters";
  strcpy(out.wifi.password, pass);

  JsonArrayConst routes = doc["routes"];
  if (routes.size() > MAX_ROUTES) return "Too many lines";
  out.routeCount = 0;
  for (JsonObjectConst r : routes) {
    RouteDef &d = out.routes[out.routeCount++];
    int kind = r["kind"] | -1;
    if (!copyText(r["route"], d.routeId, sizeof(d.routeId)) || !copyText(r["stop"], d.stopId, sizeof(d.stopId)) ||
        !copyText(r["number"], d.number, sizeof(d.number)) ||
        !copyText(r["to"], d.destination, sizeof(d.destination)) || kind < VEHICLE_BUS || kind > VEHICLE_TROLLEY) {
      return "Every line needs a short destination";
    }
    d.kind = (VehicleKind)kind;
    d.colorHex = (r["color"] | 0u) & 0xFFFFFF;
  }
  return nullptr;
}

void Config_Load() {
  Preferences prefs;
  String saved;
  if (prefs.begin("board", true)) { // fails harmlessly before the first save
    saved = prefs.getString("settings", "");
    prefs.end();
  }
  static Settings s;
  JsonDocument doc;
  if (saved.length() && !deserializeJson(doc, saved) && !parse(doc, s)) {
    g_wifi = s.wifi;
    memcpy(g_routes, s.routes, sizeof(g_routes));
    g_routeCount = s.routeCount;
    Serial.printf("[Config] saved settings, %d lines\n", g_routeCount);
    return;
  }
#ifdef WIFI_SSID
  strlcpy(g_wifi.ssid, WIFI_SSID, sizeof(g_wifi.ssid));
  strlcpy(g_wifi.password, WIFI_PASSWORD, sizeof(g_wifi.password));
#endif
#ifdef HAS_DEFAULT_ROUTES
  for (const RouteDef &r : kDefaultRoutes) {
    if (g_routeCount < MAX_ROUTES) g_routes[g_routeCount++] = r;
  }
#endif
  Serial.printf("[Config] built-in defaults, %d lines\n", g_routeCount);
}

const char *Config_Save(const char *json) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return "Could not read the settings";
  if (doc["password"].isNull()) {
    if (strcmp(doc["ssid"] | "", g_wifi.ssid) != 0) return "Enter the WiFi password";
    doc["password"] = (const char *)g_wifi.password;
  }
  static Settings s;
  const char *problem = parse(doc, s);
  if (problem) return problem;

  String text;
  serializeJson(doc, text);
  Preferences prefs;
  if (!prefs.begin("board", false)) return "Could not save";
  size_t written = prefs.putString("settings", text);
  prefs.end();
  return written == text.length() ? nullptr : "Could not save";
}

void Config_ToJson(char *buf, size_t len) {
  JsonDocument doc;
  doc["ssid"] = (const char *)g_wifi.ssid;
  doc["maxRoutes"] = MAX_ROUTES;
  JsonArray routes = doc["routes"].to<JsonArray>();
  for (int i = 0; i < g_routeCount; i++) {
    JsonObject r = routes.add<JsonObject>();
    r["route"] = (const char *)g_routes[i].routeId;
    r["stop"] = (const char *)g_routes[i].stopId;
    r["number"] = (const char *)g_routes[i].number;
    r["kind"] = (int)g_routes[i].kind;
    r["color"] = g_routes[i].colorHex;
    r["to"] = (const char *)g_routes[i].destination;
  }
  serializeJson(doc, buf, len);
}
