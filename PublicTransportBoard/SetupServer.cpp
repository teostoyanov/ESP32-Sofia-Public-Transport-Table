#include "SetupServer.h"
#include "AppState.h"
#include "Config.h"
#include "WebAssets.h"

#include <ArduinoJson.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

static volatile bool s_requested = false;
static bool s_saved;
static WebServer s_server(80);
static DNSServer s_dns;

void Setup_Request(bool on) { s_requested = on; }
bool Setup_IsRequested() { return s_requested; }

static void publish(const SetupState &state) {
  AppState_Lock();
  g_appState.setup = state;
  AppState_Unlock();
}

// Blocks other websites open on someone's phone or PC from reaching the board:
// requests must be addressed to it by its own name or address.
static bool isForUs() {
  String host = s_server.hostHeader();
  int port = host.indexOf(':');
  if (port >= 0) host = host.substring(0, port);
  if (host.equalsIgnoreCase(SETUP_HOSTNAME ".local") || host == WiFi.localIP().toString() ||
      host == WiFi.softAPIP().toString()) {
    return true;
  }
  s_server.send(403, "text/plain", "Forbidden");
  return false;
}

static void sendGzip(const char *type, const uint8_t *data, size_t len) {
  s_server.sendHeader("Content-Encoding", "gzip");
  s_server.sendHeader("Cache-Control", "no-store");
  s_server.send_P(200, type, (const char *)data, len);
}

static void handleSave() {
  if (!isForUs()) return;
  // Plain HTML forms on other sites cannot send this content type.
  if (!s_server.header("Content-Type").startsWith("application/json")) {
    s_server.send(415, "text/plain", "JSON only");
    return;
  }
  const char *problem = Config_Save(s_server.arg("plain").c_str());
  s_server.send(problem ? 400 : 200, "text/plain", problem ? problem : "Saved");
  s_saved = !problem;
}

static void handleNetworks() {
  if (!isForUs()) return;
  int n = WiFi.scanNetworks();
  JsonDocument doc;
  JsonArray list = doc.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i).length() == 0) continue;
    JsonObject o = list.add<JsonObject>();
    o["ssid"] = WiFi.SSID(i);
    o["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  s_server.send(200, "application/json", out);
}

static void registerPages() {
  static bool done = false;
  if (done) return;
  done = true;
  s_server.on("/", HTTP_GET, [] { sendGzip("text/html; charset=utf-8", web_setup_html, web_setup_html_len); });
  s_server.on("/stops.json", HTTP_GET, [] { sendGzip("application/json", web_stops_json, web_stops_json_len); });
  s_server.on("/api/networks", HTTP_GET, handleNetworks);
  s_server.on("/api/settings", HTTP_POST, handleSave);
  s_server.on("/api/settings", HTTP_GET, [] {
    if (!isForUs()) return;
    static char json[3072];
    Config_ToJson(json, sizeof(json));
    s_server.send(200, "application/json", json);
  });
  // On the hotspot, phones probe well-known addresses; sending them here makes
  // the page open by itself.
  s_server.onNotFound([] {
    s_server.sendHeader("Location", String("http://") + s_server.client().localIP().toString() + "/");
    s_server.send(302, "text/plain", "");
  });
  static const char *headers[] = {"Content-Type"};
  s_server.collectHeaders(headers, 1);
}

void Setup_Run() {
  SetupState state = {};
  bool lan = WiFi.status() == WL_CONNECTED;
  IPAddress ip;
  if (lan) {
    state.mode = SETUP_LAN;
    ip = WiFi.localIP();
    MDNS.begin(SETUP_HOSTNAME);
  } else {
    state.mode = SETUP_HOTSPOT;
    snprintf(state.hotspotPass, sizeof(state.hotspotPass), "%08u", (unsigned)(esp_random() % 100000000));
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA); // the station half is needed to scan for networks
    WiFi.softAP(SETUP_HOTSPOT_NAME, state.hotspotPass);
    ip = WiFi.softAPIP();
    s_dns.start(53, "*", ip);
  }
  snprintf(state.url, sizeof(state.url), "http://%s", ip.toString().c_str());
  registerPages();
  s_server.begin();
  s_saved = false;
  publish(state);
  Serial.printf("[Setup] open at %s (%s)\n", state.url, lan ? "home WiFi" : "hotspot");

  unsigned long lastOnline = millis();
  while (s_requested && !s_saved) {
    s_server.handleClient();
    if (lan) {
      if (WiFi.status() == WL_CONNECTED) lastOnline = millis();
      if (millis() - lastOnline > 10000) break; // WiFi is gone: come back as a hotspot
    } else {
      s_dns.processNextRequest();
      bool joined = WiFi.softAPgetStationNum() > 0;
      if (joined != state.phoneJoined) {
        state.phoneJoined = joined;
        publish(state);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }

  if (s_saved) {
    state.mode = SETUP_SAVED;
    publish(state);
    Serial.println("[Setup] saved, restarting");
    delay(2000); // let the phone get its answer and the screen say so
    ESP.restart();
  }

  s_server.stop();
  if (lan) {
    MDNS.end();
  } else {
    s_dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
  }
  publish(SetupState{});
  Serial.println("[Setup] closed");
}
