#include "Ui.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

lv_obj_t *Ui_Screen() {
  lv_obj_t *scr = lv_obj_create(nullptr);
  lv_obj_remove_style_all(scr);
  lv_obj_add_style(scr, &st_screen, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

lv_obj_t *Ui_Box(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  return o;
}

lv_obj_t *Ui_Card(lv_obj_t *parent, int x, int y, int w, int h) {
  lv_obj_t *o = Ui_Box(parent, x, y, w, h);
  lv_obj_add_style(o, &st_card, 0);
  return o;
}

void Ui_OnTap(lv_obj_t *obj, lv_event_cb_t cb, void *userData) {
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_style(obj, &st_pressed, LV_STATE_PRESSED);
  lv_obj_add_event_cb(obj, cb, LV_EVENT_CLICKED, userData);
}

lv_obj_t *Ui_Label(lv_obj_t *parent, const lv_font_t *font, lv_style_t *style) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  if (style) lv_obj_add_style(l, style, 0);
  lv_label_set_text(l, "");
  return l;
}

lv_obj_t *Ui_Icon(lv_obj_t *parent, const lv_img_dsc_t *src, lv_style_t *style) {
  lv_obj_t *img = lv_img_create(parent);
  lv_img_set_src(img, src);
  lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE);
  if (style) lv_obj_add_style(img, style, 0);
  return img;
}

const lv_img_dsc_t *Ui_StreetImage() { return UiTheme_IsNight() ? &ui_street_night : &ui_street_day; }

lv_obj_t *Ui_Street(lv_obj_t *parent) {
  lv_obj_t *img = Ui_Icon(parent, Ui_StreetImage());
  lv_obj_align(img, LV_ALIGN_BOTTOM_LEFT, 0, 0);
  return img;
}

lv_obj_t *Ui_RouteBadge(lv_obj_t *parent) {
  lv_obj_t *l = Ui_Label(parent, &ui_font_16);
  lv_obj_set_size(l, 46, 28);
  lv_obj_set_style_pad_top(l, 3, 0);
  lv_obj_set_style_radius(l, 9, 0);
  lv_obj_set_style_bg_opa(l, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(l, lv_color_white(), 0);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  return l;
}

void Ui_SetRouteBadge(lv_obj_t *badge, const RouteDef &route) {
  Ui_SetText(badge, "%s", route.number);
  lv_obj_set_style_bg_color(badge, lv_color_hex(route.colorHex), 0);
}

void Ui_SetText(lv_obj_t *label, const char *fmt, ...) {
  char buf[96];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  if (strcmp(lv_label_get_text(label), buf) != 0) lv_label_set_text(label, buf);
}

void Ui_SetImage(lv_obj_t *img, const lv_img_dsc_t *src) {
  if (lv_img_get_src(img) != src) lv_img_set_src(img, src);
}

void Ui_SetHidden(lv_obj_t *obj, bool hidden) {
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) == hidden) return;
  if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

UiHeader Ui_Header(lv_obj_t *screen, const lv_img_dsc_t *icon, const char *title, lv_event_cb_t onBack) {
  UiHeader h;
  lv_obj_t *btn = Ui_Card(screen, 8, 5, 44, 30);
  lv_obj_set_style_radius(btn, 12, 0);
  lv_obj_set_ext_click_area(btn, 8);
  lv_obj_center(Ui_Icon(btn, icon, &st_accent));
  Ui_OnTap(btn, onBack);

  h.title = Ui_Label(screen, &ui_font_16);
  lv_label_set_text(h.title, title);
  lv_obj_align(h.title, LV_ALIGN_TOP_LEFT, 62, 9);

  h.clock = Ui_Label(screen, &ui_font_16, &st_muted);
  lv_obj_align(h.clock, LV_ALIGN_TOP_RIGHT, -12, 9);

  h.offline = Ui_Icon(screen, &ui_icon_offline, &st_accent);
  lv_obj_align(h.offline, LV_ALIGN_TOP_RIGHT, -62, 10);
  return h;
}

void Ui_UpdateHeader(const UiHeader &h, const AppState &s, int64_t now) {
  char t[8] = "";
  if (Ui_ClockReady(now)) Ui_FormatTime(now, t, sizeof(t), "%H:%M");
  Ui_SetText(h.clock, "%s", t);
  Ui_SetHidden(h.offline, s.wifiConnected);
}

// Before NTP has synced the clock counts up from 1970.
bool Ui_ClockReady(int64_t now) { return now > 1700000000; }

void Ui_FormatTime(int64_t t, char *buf, size_t len, const char *fmt) {
  time_t tt = (time_t)t;
  struct tm local;
  localtime_r(&tt, &local);
  strftime(buf, len, fmt, &local);
}

int Ui_Round(float v) { return (int)lroundf(v); }

const lv_img_dsc_t *Ui_WeatherIcon(uint8_t code, bool isDay, bool large) {
#define ICON(name) (large ? &ui_wx_##name##_64 : &ui_wx_##name##_30)
  if (code <= 1) return isDay ? ICON(clear_day) : ICON(clear_night);
  if (code == 2) return isDay ? ICON(partly_day) : ICON(partly_night);
  if (code == 3) return ICON(cloudy);
  if (code <= 48) return ICON(fog);
  if (code <= 57) return ICON(drizzle);
  if (code <= 67) return ICON(rain);
  if (code <= 77) return ICON(snow);
  if (code <= 82) return ICON(rain);
  if (code <= 86) return ICON(snow);
  return ICON(thunder);
#undef ICON
}

const char *Ui_WeatherText(uint8_t code, bool isDay) {
  switch (code) {
    case 0: return isDay ? "Sunny" : "Clear";
    case 1: return "Mostly clear";
    case 2: return "Partly cloudy";
    case 3: return "Cloudy";
    case 45: case 48: return "Foggy";
    case 51: case 53: case 55: return "Drizzle";
    case 56: case 57: case 66: case 67: return "Freezing rain";
    case 61: return "Light rain";
    case 63: return "Rain";
    case 65: return "Heavy rain";
    case 71: case 77: return "Light snow";
    case 73: return "Snow";
    case 75: return "Heavy snow";
    case 80: case 81: case 82: return "Showers";
    case 85: case 86: return "Snow showers";
    default: return "Thunderstorm";
  }
}

const char *Ui_KindName(VehicleKind kind) {
  return kind == VEHICLE_TRAM ? "Tram" : kind == VEHICLE_TROLLEY ? "Trolley" : "Bus";
}

int Ui_Departures(const AppState &s, int route, int64_t now, int minutes[MAX_ETAS_PER_ROUTE]) {
  int n = 0;
  if (!Ui_ClockReady(now)) return 0;
  const RouteArrivals &ra = s.routes[route];
  for (int i = 0; i < ra.count; i++) {
    int64_t left = ra.etaEpoch[i] - now;
    if (left < -20) continue; // gone, and the next poll has not caught up yet
    minutes[n++] = left < 0 ? 0 : (int)(left / 60);
  }
  return n;
}
