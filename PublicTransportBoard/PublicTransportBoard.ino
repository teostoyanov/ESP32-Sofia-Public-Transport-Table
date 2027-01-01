/*
 * Public Transport Board
 * Waveshare ESP32-S3-Touch-LCD-2.8-V2 desk display: Sofia weather plus live
 * arrival times for the stops chosen on the phone setup page.
 * See ../README.md for setup instructions.
 */
#include <WiFi.h>
#include "Display_ST7789.h"
#include "I2C_Driver.h"
#include "LVGL_Driver.h"
#include "AppState.h"
#include "TimeManager.h"
#include "GtfsClient.h"
#include "WeatherClient.h"
#include "UiScreens.h"
#include "Config.h"
#include "SetupServer.h"

static const uint32_t kTransitIntervalMs = 15 * 1000;
static const uint32_t kWeatherIntervalMs = 10 * 60 * 1000;
static const uint32_t kWeatherRetryMs = 30 * 1000;

// Connects WiFi and reconnects it in the background if it ever drops. Also runs
// the setup server, so only this task ever changes the WiFi state.
static void wifiTask(void *param) {
  (void)param;
  for (;;) {
    if (Setup_IsRequested()) Setup_Run(); // returns once the setup screen is closed

    if (g_wifi.ssid[0] && WiFi.status() != WL_CONNECTED) {
      Serial.println("[WiFi] connecting...");
      WiFi.disconnect();
      WiFi.begin(g_wifi.ssid, g_wifi.password);
      unsigned long start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 20000 && !Setup_IsRequested()) {
        vTaskDelay(pdMS_TO_TICKS(250));
      }
      Serial.println(WiFi.status() == WL_CONNECTED ? "[WiFi] connected" : "[WiFi] not connected, will retry");
    }
    AppState_Lock();
    g_appState.wifiConnected = WiFi.status() == WL_CONNECTED;
    AppState_Unlock();
    for (int i = 0; i < 20 && !Setup_IsRequested(); i++) vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// All HTTPS traffic runs in this one task, so only a single TLS session's
// worth of internal RAM is ever in use.
static void networkTask(void *param) {
  (void)param;
  uint32_t weatherAt = millis();
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(500));
      if (millis() < 30000) continue; // still booting, not a failure yet
    }
    if ((int32_t)(millis() - weatherAt) >= 0) {
      bool ok = Weather_Poll();
      weatherAt = millis() + (ok ? kWeatherIntervalMs : kWeatherRetryMs);
    }
    Gtfs_Poll();
    Serial.printf("[Mem] internal free %u (min %u), psram free %u, stack left %u\n",
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                  (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    vTaskDelay(pdMS_TO_TICKS(kTransitIntervalMs));
  }
}

void setup() {
  Serial.begin(115200);

  I2C_Init();
  Backlight_Init();
  LCD_Init(); // also initializes the touch controller
  Lvgl_Init();

  AppState_Init();
  Config_Load();
  g_appState.hasWifiConfig = g_wifi.ssid[0] != 0;
  WiFi.mode(WIFI_STA);
  Time_Init();
  Ui_Init(); // usable straight away; data fills in once WiFi is up

  xTaskCreatePinnedToCore(wifiTask, "wifi", 10240, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 1, nullptr, 0);
}

void loop() {
  Lvgl_Loop();
  vTaskDelay(pdMS_TO_TICKS(5));
}
