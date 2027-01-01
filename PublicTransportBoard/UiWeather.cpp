// Weather: a "Today" page (now + next hours) and a "5 days" page, side by side.
// Swipe, or tap the switch in the header.
#include "Ui.h"

#define HOURS 6
#define DAYS 5
#define BAR_X 176
#define BAR_W 74

static UiHeader s_header;
static lv_obj_t *s_pager, *s_tabThumb, *s_tabs[2];
static lv_obj_t *s_icon, *s_temp, *s_text, *s_feels, *s_wind, *s_humidity, *s_loading, *s_church, *s_street, *s_pages[2];
static struct { lv_obj_t *box, *time, *icon, *temp, *rain; } s_hours[HOURS];
static struct { lv_obj_t *card, *name, *icon, *rain, *low, *high, *fill; } s_days[DAYS];

static void goHome(lv_event_t *) { Ui_Show(PAGE_HOME); }

static void onTab(lv_event_t *e) {
  lv_obj_scroll_to_x(s_pager, (intptr_t)lv_event_get_user_data(e) * UI_W, LV_ANIM_ON);
}

static void onScroll(lv_event_t *) {
  int x = lv_obj_get_scroll_x(s_pager);
  x = LV_CLAMP(0, x, UI_W);
  lv_obj_set_x(s_tabThumb, 2 + x * 60 / UI_W);
  for (int i = 0; i < 2; i++) {
    bool on = (x > UI_W / 2) == (i == 1);
    lv_obj_set_style_text_opa(s_tabs[i], on ? LV_OPA_COVER : LV_OPA_70, 0);
  }
}

static void buildTabs(lv_obj_t *scr) {
  lv_obj_t *bar = Ui_Box(scr, 126, 5, 124, 30);
  lv_obj_add_style(bar, &st_track, 0);
  s_tabThumb = Ui_Box(bar, 2, 2, 60, 26);
  lv_obj_add_style(s_tabThumb, &st_card, 0);
  lv_obj_set_style_radius(s_tabThumb, LV_RADIUS_CIRCLE, 0);
  static const char *names[] = {"Today", "5 days"};
  for (int i = 0; i < 2; i++) {
    lv_obj_t *hit = Ui_Box(bar, i * 62, 0, 62, 30);
    lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(hit, 6);
    lv_obj_add_event_cb(hit, onTab, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    s_tabs[i] = Ui_Label(hit, &ui_font_13);
    lv_label_set_text(s_tabs[i], names[i]);
    lv_obj_center(s_tabs[i]);
  }
}

static void buildToday(lv_obj_t *page) {
  lv_obj_t *now = Ui_Card(page, 8, 0, 304, 92);
  lv_obj_align(Ui_Icon(now, &ui_city_shadow, &st_shadow), LV_ALIGN_BOTTOM_MID, 0, 0);
  s_icon = Ui_Icon(now, &ui_wx_cloudy_64);
  lv_obj_set_pos(s_icon, 6, 14);
  s_temp = Ui_Label(now, &ui_font_54);
  lv_obj_set_pos(s_temp, 76, 9);
  s_text = Ui_Label(now, &ui_font_16);
  lv_obj_set_pos(s_text, 172, 11);
  s_feels = Ui_Label(now, &ui_font_13, &st_muted);
  lv_obj_set_pos(s_feels, 172, 35);
  lv_obj_set_pos(Ui_Icon(now, &ui_icon_wind, &st_muted), 171, 59);
  s_wind = Ui_Label(now, &ui_font_13, &st_muted);
  lv_obj_set_pos(s_wind, 191, 58);
  lv_obj_set_pos(Ui_Icon(now, &ui_icon_drop, &st_muted), 245, 59);
  s_humidity = Ui_Label(now, &ui_font_13, &st_muted);
  lv_obj_set_pos(s_humidity, 262, 58);

  lv_obj_t *strip = Ui_Card(page, 8, 100, 304, 92);
  for (int i = 0; i < HOURS; i++) {
    auto &h = s_hours[i];
    h.box = Ui_Box(strip, 2 + i * 50, 0, 50, 92);
    h.time = Ui_Label(h.box, &ui_font_13, &st_muted);
    lv_obj_align(h.time, LV_ALIGN_TOP_MID, 0, 5);
    h.icon = Ui_Icon(h.box, &ui_wx_cloudy_30);
    lv_obj_align(h.icon, LV_ALIGN_TOP_MID, 0, 22);
    h.temp = Ui_Label(h.box, &ui_font_16);
    lv_obj_align(h.temp, LV_ALIGN_TOP_MID, 2, 51);
    h.rain = Ui_Label(h.box, &ui_font_13, &st_rain);
    lv_obj_align(h.rain, LV_ALIGN_TOP_MID, 0, 71);
  }
}

static void buildDays(lv_obj_t *page) {
  s_street = Ui_Street(page);
  for (int i = 0; i < DAYS; i++) {
    auto &d = s_days[i];
    d.card = Ui_Card(page, 8, i * 33, 304, 31);
    lv_obj_set_style_radius(d.card, 12, 0);
    d.name = Ui_Label(d.card, &ui_font_16);
    lv_obj_align(d.name, LV_ALIGN_LEFT_MID, 12, 0);
    d.icon = Ui_Icon(d.card, &ui_wx_cloudy_30);
    lv_obj_align(d.icon, LV_ALIGN_LEFT_MID, 56, 0);
    d.rain = Ui_Label(d.card, &ui_font_13, &st_rain);
    lv_obj_align(d.rain, LV_ALIGN_LEFT_MID, 92, 0);
    d.low = Ui_Label(d.card, &ui_font_16, &st_muted);
    lv_obj_align(d.low, LV_ALIGN_RIGHT_MID, -(304 - BAR_X + 6), 0);
    lv_obj_t *track = Ui_Box(d.card, BAR_X, 13, BAR_W, 6);
    lv_obj_add_style(track, &st_track, 0);
    d.fill = Ui_Box(track, 0, 0, BAR_W, 6);
    lv_obj_add_style(d.fill, &st_fill, 0);
    d.high = Ui_Label(d.card, &ui_font_16);
    lv_obj_align(d.high, LV_ALIGN_RIGHT_MID, -12, 0);
  }
}

lv_obj_t *UiWeather_Build() {
  lv_obj_t *scr = Ui_Screen();
  s_header = Ui_Header(scr, &ui_icon_home, "Sofia", goHome);

  lv_obj_align(s_header.offline, LV_ALIGN_TOP_LEFT, 105, 10); // the tabs take its usual spot

  s_pager = Ui_Box(scr, 0, 42, UI_W, 198);
  lv_obj_add_flag(s_pager, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLL_ONE);
  lv_obj_clear_flag(s_pager, LV_OBJ_FLAG_SCROLL_ELASTIC);
  lv_obj_set_scroll_dir(s_pager, LV_DIR_HOR);
  lv_obj_set_scroll_snap_x(s_pager, LV_SCROLL_SNAP_START);
  lv_obj_set_scrollbar_mode(s_pager, LV_SCROLLBAR_MODE_OFF);
  for (int i = 0; i < 2; i++) {
    s_pages[i] = Ui_Box(s_pager, i * UI_W, 0, UI_W, 198);
    lv_obj_add_flag(s_pages[i], LV_OBJ_FLAG_SNAPPABLE);
  }
  buildToday(s_pages[0]);
  buildDays(s_pages[1]);
  buildTabs(scr);
  lv_obj_add_event_cb(s_pager, onScroll, LV_EVENT_SCROLL, nullptr);
  onScroll(nullptr);

  s_loading = Ui_Label(scr, &ui_font_16, &st_muted);
  lv_obj_set_style_text_align(s_loading, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(s_loading, LV_ALIGN_CENTER, 0, 88);
  s_church = Ui_Icon(scr, &ui_cathedral);
  lv_obj_align(s_church, LV_ALIGN_CENTER, 0, 2);
  return scr;
}

void UiWeather_Update(const AppState &s, int64_t now) {
  Ui_UpdateHeader(s_header, s, now);
  const WeatherState &w = s.weather;
  Ui_SetHidden(s_loading, w.valid);
  Ui_SetHidden(s_church, w.valid);
  Ui_SetImage(s_street, Ui_StreetImage());
  Ui_SetHidden(s_pager, !w.valid);
  if (!w.valid) {
    Ui_SetText(s_loading, "%s", s.wifiConnected ? "Looking out of the window…" : "Waiting for WiFi…");
    return;
  }

  Ui_SetImage(s_icon, Ui_WeatherIcon(w.code, w.isDay, true));
  bool wide = Ui_Round(w.temp) <= -10; // "-12°" does not fit in the large font
  lv_obj_set_style_text_font(s_temp, wide ? &ui_font_30 : &ui_font_54, 0);
  lv_obj_set_y(s_temp, wide ? 25 : 9);
  Ui_SetText(s_temp, "%d°", Ui_Round(w.temp));
  Ui_SetText(s_text, "%s", Ui_WeatherText(w.code, w.isDay));
  if (now - w.updatedAt > 3600 && Ui_ClockReady(now)) {
    char t[8];
    Ui_FormatTime(w.updatedAt, t, sizeof(t), "%H:%M");
    Ui_SetText(s_feels, "As of %s", t);
  } else {
    Ui_SetText(s_feels, "Feels like %d°", Ui_Round(w.feelsLike));
  }
  Ui_SetText(s_wind, "%d km/h", Ui_Round(w.windKmh));
  Ui_SetText(s_humidity, "%u%%", w.humidity);

  int n = 0;
  for (int i = 0; i < w.hourCount && n < HOURS; i++) {
    const WeatherHour &src = w.hours[i];
    if (src.time <= now) continue; // the current hour is already shown above
    auto &h = s_hours[n++];
    char t[8];
    Ui_FormatTime(src.time, t, sizeof(t), "%H:%M");
    Ui_SetText(h.time, "%s", t);
    Ui_SetImage(h.icon, Ui_WeatherIcon(src.code, src.isDay, false));
    Ui_SetText(h.temp, "%d°", Ui_Round(src.temp));
    if (src.rainChance >= 10) Ui_SetText(h.rain, "%u%%", src.rainChance);
    else Ui_SetText(h.rain, "%s", "");
    Ui_SetHidden(h.box, false);
  }
  for (; n < HOURS; n++) Ui_SetHidden(s_hours[n].box, true);

  const WeatherDay *days[DAYS];
  n = 0;
  float lo = 100, hi = -100;
  for (int i = 0; i < w.dayCount && n < DAYS; i++) {
    if (w.days[i].time <= now) continue; // today and earlier
    days[n++] = &w.days[i];
    lo = LV_MIN(lo, w.days[i].low);
    hi = LV_MAX(hi, w.days[i].high);
  }
  float span = LV_MAX(hi - lo, 1.0f);
  for (int i = 0; i < DAYS; i++) {
    auto &d = s_days[i];
    Ui_SetHidden(d.card, i >= n);
    if (i >= n) continue;
    char name[8];
    Ui_FormatTime(days[i]->time, name, sizeof(name), "%a");
    Ui_SetText(d.name, "%s", name);
    Ui_SetImage(d.icon, Ui_WeatherIcon(days[i]->code, true, false));
    if (days[i]->rainChance >= 10) Ui_SetText(d.rain, "%u%%", days[i]->rainChance);
    else Ui_SetText(d.rain, "%s", "");
    Ui_SetText(d.low, "%d°", Ui_Round(days[i]->low));
    Ui_SetText(d.high, "%d°", Ui_Round(days[i]->high));
    int x = (int)((days[i]->low - lo) / span * BAR_W);
    int width = (int)((days[i]->high - days[i]->low) / span * BAR_W);
    width = LV_MAX(width, 6);
    lv_obj_set_pos(d.fill, LV_MIN(x, BAR_W - width), 0);
    lv_obj_set_width(d.fill, width);
  }
}
