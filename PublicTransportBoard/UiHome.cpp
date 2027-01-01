// Main menu: clock plus two live tiles leading to weather and transport.
#include "Ui.h"
#include <time.h>

static lv_obj_t *s_greeting, *s_clock, *s_date, *s_offline, *s_sofia, *s_nudgeCard, *s_nudgeIcon, *s_nudge;
static lv_obj_t *s_wxIcon, *s_wxTemp, *s_wxText, *s_wxRange;
static lv_obj_t *s_badge, *s_eta, *s_etaUnit, *s_dest, *s_then;

static void openPage(lv_event_t *e) { Ui_Show((UiPage)(intptr_t)lv_event_get_user_data(e)); }

static lv_obj_t *buildTile(lv_obj_t *scr, int x, const char *title, UiPage page) {
  lv_obj_t *tile = Ui_Card(scr, x, 104, 148, 128);
  Ui_OnTap(tile, openPage, (void *)(intptr_t)page);
  lv_obj_t *t = Ui_Label(tile, &ui_font_16, &st_accent);
  lv_label_set_text(t, title);
  lv_obj_set_pos(t, 12, 7);
  lv_obj_align(Ui_Icon(tile, &ui_icon_chevron, &st_accent), LV_ALIGN_TOP_RIGHT, -8, 11);
  return tile;
}

static lv_obj_t *tileLine(lv_obj_t *tile, int y, const lv_font_t *font, lv_style_t *style) {
  lv_obj_t *l = Ui_Label(tile, font, style);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_set_size(l, 126, lv_font_get_line_height(font));
  lv_obj_set_pos(l, 12, y);
  return l;
}

lv_obj_t *UiHome_Build() {
  lv_obj_t *scr = Ui_Screen();
  s_sofia = Ui_Icon(scr, &ui_sofia_day);

  s_clock = Ui_Label(scr, &ui_font_54);
  lv_obj_set_pos(s_clock, 14, 6);
  s_greeting = Ui_Label(scr, &ui_font_16, &st_accent);
  lv_obj_align(s_greeting, LV_ALIGN_TOP_RIGHT, -16, 30);
  s_date = Ui_Label(scr, &ui_font_16);
  lv_obj_align(s_date, LV_ALIGN_TOP_RIGHT, -16, 50);
  s_offline = Ui_Icon(scr, &ui_icon_offline, &st_accent);
  lv_obj_align(s_offline, LV_ALIGN_TOP_RIGHT, -46, 7);

  lv_obj_t *gear = Ui_Box(scr, UI_W - 42, 0, 42, 32);
  lv_obj_align(Ui_Icon(gear, &ui_icon_gear, &st_muted), LV_ALIGN_TOP_RIGHT, -14, 7);
  lv_obj_add_flag(gear, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(gear, 10);
  lv_obj_add_event_cb(gear, openPage, LV_EVENT_CLICKED, (void *)(intptr_t)PAGE_SETUP);

  s_nudgeCard = Ui_Card(scr, 8, 73, 304, 27); // covers the street, not the domes
  lv_obj_set_style_radius(s_nudgeCard, 13, 0);
  s_nudgeIcon = Ui_Icon(s_nudgeCard, &ui_wx_rain_30);
  lv_obj_set_pos(s_nudgeIcon, 8, -2);
  s_nudge = Ui_Label(s_nudgeCard, &ui_font_16);
  lv_obj_set_pos(s_nudge, 43, 2);

  lv_obj_t *wx = buildTile(scr, 8, "Weather", PAGE_WEATHER);
  s_wxIcon = Ui_Icon(wx, &ui_wx_cloudy_64);
  lv_obj_set_pos(s_wxIcon, 8, 26);
  s_wxTemp = Ui_Label(wx, &ui_font_30);
  lv_obj_set_pos(s_wxTemp, 80, 36);
  s_wxText = tileLine(wx, 86, &ui_font_16, nullptr);
  s_wxRange = tileLine(wx, 106, &ui_font_13, &st_muted);

  lv_obj_t *tr = buildTile(scr, 164, "Transport", PAGE_TRANSPORT);
  s_badge = Ui_RouteBadge(tr);
  lv_obj_set_pos(s_badge, 12, 43);
  s_eta = Ui_Label(tr, &ui_font_30);
  lv_obj_set_pos(s_eta, 68, 36);
  s_etaUnit = Ui_Label(tr, &ui_font_16, &st_muted);
  s_dest = tileLine(tr, 86, &ui_font_16, nullptr);
  s_then = tileLine(tr, 106, &ui_font_13, &st_muted);
  return scr;
}

static void updateTransport(const AppState &s, int64_t now) {
  // The two soonest departures across all lines.
  int first = -1, second = -1, m1 = 0, m2 = 0;
  for (int r = 0; r < g_routeCount; r++) {
    int mins[MAX_ETAS_PER_ROUTE];
    int n = Ui_Departures(s, r, now, mins);
    for (int i = 0; i < n; i++) {
      if (first < 0 || mins[i] < m1) {
        second = first, m2 = m1;
        first = r, m1 = mins[i];
      } else if (second < 0 || mins[i] < m2) {
        second = r, m2 = mins[i];
      }
    }
  }

  Ui_SetHidden(s_badge, first < 0);
  if (first < 0) {
    Ui_SetText(s_eta, "%s", "");
    Ui_SetText(s_etaUnit, "%s", "");
    Ui_SetText(s_dest, "%s", g_routeCount == 0 ? "No lines yet" : AppState_IsDataStale(s) ? "No live data" : s.everSucceeded ? "No departures" : "Loading…");
    Ui_SetText(s_then, "%s", g_routeCount == 0 ? "Add them in Setup" : AppState_IsDataStale(s) ? "Still trying…" : "");
    return;
  }
  Ui_SetRouteBadge(s_badge, g_routes[first]);
  if (m1 == 0) Ui_SetText(s_eta, "now");
  else Ui_SetText(s_eta, "%d", m1 < 100 ? m1 : m1 / 60);
  Ui_SetText(s_etaUnit, "%s", m1 == 0 ? "" : m1 < 100 ? "min" : "h");
  lv_obj_align_to(s_etaUnit, s_eta, LV_ALIGN_OUT_RIGHT_BOTTOM, 4, -5);
  Ui_SetText(s_dest, "%s", g_routes[first].destination);
  if (second < 0) Ui_SetText(s_then, "%s", "");
  else if (m2 == 0) Ui_SetText(s_then, "%s also now", g_routes[second].number);
  else Ui_SetText(s_then, "then %s in %d min", g_routes[second].number, m2);
}

void UiHome_Update(const AppState &s, int64_t now) {
  Ui_SetImage(s_sofia, UiTheme_IsNight() ? &ui_sofia_night : &ui_sofia_day);
  if (Ui_ClockReady(now)) {
    char t[24];
    Ui_FormatTime(now, t, sizeof(t), "%H:%M");
    Ui_SetText(s_clock, "%s", t);
    Ui_FormatTime(now, t, sizeof(t), "%a, ");
    time_t tt = (time_t)now;
    struct tm local;
    localtime_r(&tt, &local);
    char month[8];
    Ui_FormatTime(now, month, sizeof(month), "%b");
    Ui_SetText(s_date, "%s%d %s", t, local.tm_mday, month);
    int h = local.tm_hour;
    Ui_SetText(s_greeting, "%s", h < 5 ? "Good night" : h < 12 ? "Good morning" : h < 18 ? "Good afternoon" : h < 23 ? "Good evening" : "Good night");
  } else {
    Ui_SetText(s_clock, "--:--");
    Ui_SetText(s_greeting, "Hello!");
    Ui_SetText(s_date, "%s", s.wifiConnected ? "Getting the time…" : s.hasWifiConfig ? "Joining WiFi…" : "Tap the gear");
  }
  Ui_SetHidden(s_offline, s.wifiConnected);

  const WeatherState &w = s.weather;
  Ui_SetHidden(s_wxIcon, !w.valid);
  if (w.valid) {
    Ui_SetImage(s_wxIcon, Ui_WeatherIcon(w.code, w.isDay, true));
    Ui_SetText(s_wxTemp, "%d°", Ui_Round(w.temp));
    Ui_SetText(s_wxText, "%s", Ui_WeatherText(w.code, w.isDay));
    for (int i = 0; i < w.dayCount; i++) {
      if (now >= w.days[i].time && (i + 1 == w.dayCount || now < w.days[i + 1].time)) {
        Ui_SetText(s_wxRange, "High %d°  Low %d°", Ui_Round(w.days[i].high), Ui_Round(w.days[i].low));
      }
    }
  } else {
    Ui_SetText(s_wxText, "Loading…");
  }
  updateTransport(s, now);

  char nudge[48];
  const lv_img_dsc_t *icon = Ui_ClockReady(now) ? UiNudge_Pick(w, now, nudge, sizeof(nudge)) : nullptr;
  Ui_SetHidden(s_nudgeCard, !icon);
  if (icon) {
    Ui_SetImage(s_nudgeIcon, icon);
    Ui_SetText(s_nudge, "%s", nudge);
  }
}
