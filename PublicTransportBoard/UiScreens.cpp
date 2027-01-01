// Navigation, periodic refresh and the day/night switch.
#include "UiScreens.h"
#include "Ui.h"
#include "SetupServer.h"
#include <time.h>

typedef lv_obj_t *(*BuildFn)();
typedef void (*UpdateFn)(const AppState &, int64_t);
static const struct { BuildFn build; UpdateFn update; } kPages[PAGE_COUNT] = {
    {UiHome_Build, UiHome_Update},
    {UiWeather_Build, UiWeather_Update},
    {UiTransport_Build, UiTransport_Update},
    {UiLine_Build, UiLine_Update},
    {UiSetup_Build, UiSetup_Update},
};
static lv_obj_t *s_screens[PAGE_COUNT];
static UiPage s_page = PAGE_HOME;
static int s_night = -1; // unknown until the first refresh

static bool isNight(const WeatherState &w, int64_t now) {
  if (!Ui_ClockReady(now)) return false;
  for (int i = 0; i < w.dayCount; i++) {
    if (now >= w.days[i].time && now < w.days[i].time + 86400) {
      return now < w.days[i].sunrise || now >= w.days[i].sunset;
    }
  }
  time_t t = (time_t)now; // no forecast yet: a fair guess
  struct tm local;
  localtime_r(&t, &local);
  return local.tm_hour < 7 || local.tm_hour >= 19;
}

static void refresh() {
  AppState_Lock();
  static AppState s;
  s = g_appState;
  AppState_Unlock();
  int64_t now = time(nullptr);

  int night = isNight(s.weather, now);
  if (night != s_night) {
    s_night = night;
    UiTheme_Set(night);
  }
  kPages[s_page].update(s, now);
}

void Ui_Show(UiPage page) {
  UiPage from = s_page;
  s_page = page;
  if (page != from) Setup_Request(page == PAGE_SETUP); // reachable only while on screen
  refresh(); // fill it in before it slides into view
  if (page == from) return;
  // Pages are ordered by depth: deeper slides in from the right, back from the left.
  lv_scr_load_anim(s_screens[page], page > from ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
}

static void onTick(lv_timer_t *) { refresh(); }

void Ui_Init() {
  UiTheme_Init();
  for (int i = 0; i < PAGE_COUNT; i++) s_screens[i] = kPages[i].build();
  lv_scr_load(s_screens[PAGE_HOME]);
  refresh();
  lv_timer_create(onTick, 500, nullptr);
}
