// Renders the real UI code on a PC and writes one .ppm per scene, driving it
// with simulated taps. See build.sh.
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <time.h>
#include "AppState.h"
#include "UiScreens.h"
#include "SetupServer.h"

RouteDef g_routes[MAX_ROUTES] = {
    {"R1", "S1", "94", VEHICLE_BUS, 0xBE1E2D, "Studentski Grad"},
    {"R2", "S1", "9", VEHICLE_TROLLEY, 0x27AAE1, "Borovo"},
    {"R3", "S2", "10", VEHICLE_TRAM, 0xF7941D, "Витоша"},
    {"R4", "S2", "5", VEHICLE_TRAM, 0xF7941D, "Knyazhevo"},
};
int g_routeCount = 4;
void Setup_Request(bool on) { printf("setup %s\n", on ? "open" : "closed"); }

static lv_color_t s_fb[240][320], s_buf[320 * 40];
static time_t s_now;
static bool s_pressed;
static lv_point_t s_point;
static std::string s_out;
uint8_t LCD_Backlight = 50;
void Set_Backlight(uint8_t) {}
extern "C" time_t time(time_t *t) { if (t) *t = s_now; return s_now; }

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *px) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) s_fb[y][x] = *px++;
  lv_disp_flush_ready(d);
}
static void readTouch(lv_indev_drv_t *, lv_indev_data_t *d) {
  d->point = s_point;
  d->state = s_pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}
static void run(int ms) {
  for (int i = 0; i < ms; i += 5) { lv_tick_inc(5); lv_timer_handler(); }
}
static void tap(int x, int y, int settle = 1100) {
  s_point = {(lv_coord_t)x, (lv_coord_t)y};
  s_pressed = true; run(60);
  s_pressed = false; run(settle);
}
static void swipe(int x0, int x1, int y) {
  s_pressed = true;
  for (int i = 0; i <= 10; i++) { s_point = {(lv_coord_t)(x0 + (x1 - x0) * i / 10), (lv_coord_t)y}; run(20); }
  s_pressed = false; run(900);
}
static void shot(const char *name) {
  FILE *f = fopen((s_out + "/" + name + ".ppm").c_str(), "wb");
  fprintf(f, "P6 320 240 255\n");
  for (auto &row : s_fb) for (auto &c : row) {
    lv_color32_t c32; c32.full = lv_color_to32(c);
    fputc(c32.ch.red, f); fputc(c32.ch.green, f); fputc(c32.ch.blue, f);
  }
  fclose(f);
}

static void sample(time_t now, int code) {
  s_now = now;
  AppState &a = g_appState;
  a = {};
  a.wifiConnected = a.everSucceeded = a.hasWifiConfig = true;
  const int etas[][3] = {{7, 21, 37}, {1, 30, 51}, {0, 18, 33}, {14, 29, 104}};
  for (int r = 0; r < g_routeCount; r++) {
    a.routes[r].count = 3;
    for (int i = 0; i < 3; i++) a.routes[r].etaEpoch[i] = now + etas[r % 4][i] * 60 + 5;
  }
  WeatherState &w = a.weather;
  w = {};
  w.valid = true; w.updatedAt = now; w.temp = 8.3f; w.feelsLike = -5.8f; w.humidity = 100; w.windKmh = 14.3f; w.code = code;
  struct tm l = *localtime(&now);
  w.isDay = l.tm_hour >= 8 && l.tm_hour < 17;
  const int hc[] = {3, 2, 1, 51, 61, 71, 95, 45, 80, 0, 0, 0}, hp[] = {0, 0, 5, 20, 53, 100, 40, 10, 0, 0, 0, 0};
  const float ht[] = {8.3f, 8.7f, -12.4f, 7, 3.8f, -0.3f, 2.9f, 2.5f, 1.2f, 1, 1, 1};
  w.hourCount = 12;
  for (int i = 0; i < 12; i++) {
    time_t t = now - now % 3600 + i * 3600;
    int h = localtime(&t)->tm_hour;
    w.hours[i] = {t, ht[i], (uint8_t)hp[i], (uint8_t)hc[i], h >= 8 && h < 17};
  }
  const int dc[] = {61, 45, 0, 63, 71, 95, 2}, dp[] = {63, 10, 0, 68, 100, 32, 0};
  const float hi[] = {8.7f, 12.5f, 10, 5, 0.5f, -12, 4}, lo[] = {-2.4f, -0.7f, 1.2f, -0.3f, -11.7f, -15, 0};
  time_t midnight = now - l.tm_hour * 3600 - l.tm_min * 60 - l.tm_sec;
  w.dayCount = 7;
  for (int i = 0; i < 7; i++) {
    time_t d = midnight + i * 86400;
    w.days[i] = {d, d + 7 * 3600 + 57 * 60, d + 17 * 3600 + 3 * 60, hi[i], lo[i], (uint8_t)dp[i], (uint8_t)dc[i]};
  }
}

static void tour(const std::string &p) {
  run(1200);                shot((p + "1-home").c_str());
  tap(80, 170);             shot((p + "2-weather").c_str());
  swipe(280, 40, 140);      shot((p + "3-days").c_str());
  tap(155, 20);             shot((p + "3b-tab-back").c_str());
  tap(30, 20); tap(240, 170); shot((p + "4-transport").c_str());
  tap(150, 110, 2500);      shot((p + "5-line").c_str());
  tap(150, 150, 2500);      shot((p + "6-next-line").c_str());
  tap(150, 150, 450);       shot((p + "6b-leaving").c_str());
  run(700);                 shot((p + "6c-arriving").c_str());
  run(2500);
  tap(150, 150, 2500); // round to the bus
  shot((p + "6d-bus").c_str());
  tap(30, 20); tap(30, 20); shot((p + "7-home-again").c_str());
}

// One home screen per kind of nudge.
static void nudges(time_t now) {
  struct { const char *name; void (*change)(WeatherState &); } cases[] = {
      {"none", [](WeatherState &) {}},
      {"rain", [](WeatherState &w) { w.hours[3].code = 61; w.hours[3].rainChance = 60; }},
      {"unlikely-rain", [](WeatherState &w) { w.hours[3].code = 61; w.hours[3].rainChance = 20; }},
      {"stopping", [](WeatherState &w) { w.code = w.hours[0].code = w.hours[1].code = 63; }},
      {"wet-for-hours", [](WeatherState &w) { w.code = 63; for (auto &h : w.hours) h.code = 63; }},
      {"snow", [](WeatherState &w) { w.hours[4].code = 73; w.hours[4].rainChance = 90; }},
      {"storm", [](WeatherState &w) { w.hours[2].code = 95; w.hours[2].rainChance = 90; }},
      {"wind", [](WeatherState &w) { w.windKmh = 52; }},
      {"freezing", [](WeatherState &w) { w.hours[6].temp = -1; }},
      {"hot", [](WeatherState &w) { w.days[0].high = 36; w.days[1].high = 36; w.updatedAt -= 5 * 3600; s_now -= 5 * 3600; }},
      {"colder", [](WeatherState &w) { w.days[1].high = 1; }},
      {"old-forecast", [](WeatherState &w) { w.days[1].high = 1; w.updatedAt -= 4 * 3600; }},
  };
  for (auto &c : cases) {
    sample(now, 2);
    WeatherState &w = g_appState.weather;
    for (auto &h : w.hours) { h.code = 2; h.temp = 8; h.rainChance = 0; }
    for (auto &d : w.days) { d.high = 9; d.code = 2; }
    c.change(w);
    run(700);
    shot((std::string("nudge-") + c.name).c_str());
  }
  sample(now + 4 * 3600, 2); // a quiet evening: the whole night skyline
  for (auto &h : g_appState.weather.hours) { h.code = 2; h.temp = 8; }
  for (auto &d : g_appState.weather.days) d.high = 9;
  run(700); shot("nudge-none-night");
}

static void setupScreens() {
  tap(300, 12);
  SetupState &st = g_appState.setup;
  shot("setup-1-opening");
  st = {SETUP_LAN, "http://192.168.0.123", "", false}; run(700); shot("setup-2-lan");
  st = {SETUP_HOTSPOT, "http://192.168.4.1", "40718263", false}; run(700); shot("setup-3-hotspot");
  st.phoneJoined = true; run(700); shot("setup-4-joined");
  st.mode = SETUP_SAVED; run(700); shot("setup-5-saved");
  st = {};
  tap(30, 20);
}

int main(int, char **argv) {
  s_out = argv[1];
  setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1);
  lv_init();
  static lv_disp_draw_buf_t db;
  lv_disp_draw_buf_init(&db, s_buf, nullptr, 320 * 40);
  static lv_disp_drv_t dd;
  lv_disp_drv_init(&dd);
  dd.hor_res = 320; dd.ver_res = 240; dd.flush_cb = flush; dd.draw_buf = &db;
  lv_disp_drv_register(&dd);
  static lv_indev_drv_t id;
  lv_indev_drv_init(&id);
  id.type = LV_INDEV_TYPE_POINTER; id.read_cb = readTouch;
  lv_indev_drv_register(&id);

  AppState_Init();
  s_now = 5; // booted, no WiFi, no clock
  Ui_Init();
  run(1200); shot("boot-1-home");
  tap(80, 170); shot("boot-2-weather");
  tap(30, 20); tap(240, 170); shot("boot-3-transport");
  tap(30, 20);
  sample(1798809000, 2);  tour("day-");   // Fri 1 Jan 2027, 15:10
  sample(1798823400, 61); tour("night-"); // 19:10
  setupScreens();
  nudges(1798809000);
  sample(1798823400, 61);
  for (auto &r : g_appState.routes) r.count = 0;
  g_appState.consecutiveFailures = 5; g_appState.wifiConnected = false;
  g_appState.weather.updatedAt -= 7200; g_appState.weather.temp = -12;
  run(1200); shot("offline-1-home");
  tap(80, 170); shot("offline-2-weather");
  tap(30, 20); tap(240, 170); shot("offline-3-transport");
}
