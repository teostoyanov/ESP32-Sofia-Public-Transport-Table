#pragma once
// Internal to the Ui*.cpp files: theme, shared widgets and screen interfaces.

#include <lvgl.h>
#include "AppState.h"
#include "UiAssets.h"

#define UI_W 320
#define UI_H 240

// --- Theme: every colour comes from these styles, so switching between day
// and night only means updating them (see UiTheme.cpp). ---
extern lv_style_t st_screen;  // page background + default text colour
extern lv_style_t st_card;    // rounded card
extern lv_style_t st_pressed; // card while touched
extern lv_style_t st_muted;   // secondary text and icons
extern lv_style_t st_accent;  // highlighted text and icons
extern lv_style_t st_rain;    // rain chance
extern lv_style_t st_track;   // temperature bar background
extern lv_style_t st_fill;    // temperature bar / selected tab
extern lv_style_t st_shadow;  // city silhouette

void UiTheme_Init();
// Applies the day or night palette and eases the backlight towards it.
void UiTheme_Set(bool night);
bool UiTheme_IsNight();

// --- Widgets ---
lv_obj_t *Ui_Screen();
// Plain container without scrolling or touch handling.
lv_obj_t *Ui_Box(lv_obj_t *parent, int x, int y, int w, int h);
lv_obj_t *Ui_Card(lv_obj_t *parent, int x, int y, int w, int h);
// Makes a card tappable, with pressed feedback.
void Ui_OnTap(lv_obj_t *obj, lv_event_cb_t cb, void *userData = nullptr);
lv_obj_t *Ui_Label(lv_obj_t *parent, const lv_font_t *font, lv_style_t *style = nullptr);
lv_obj_t *Ui_Icon(lv_obj_t *parent, const lv_img_dsc_t *src, lv_style_t *style = nullptr);
// Strip of pixel-art houses along the foot of a screen; set its source with
// Ui_StreetImage() on update, as it differs by day and night.
lv_obj_t *Ui_Street(lv_obj_t *parent);
const lv_img_dsc_t *Ui_StreetImage();
// Coloured rounded badge with the line number.
lv_obj_t *Ui_RouteBadge(lv_obj_t *parent);
void Ui_SetRouteBadge(lv_obj_t *badge, const RouteDef &route);
// Setters that skip the redraw when nothing changed.
void Ui_SetText(lv_obj_t *label, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void Ui_SetImage(lv_obj_t *img, const lv_img_dsc_t *src);
void Ui_SetHidden(lv_obj_t *obj, bool hidden);

// Top bar: back/home button, title, offline icon and clock.
struct UiHeader {
  lv_obj_t *title, *clock, *offline;
};
UiHeader Ui_Header(lv_obj_t *screen, const lv_img_dsc_t *icon, const char *title, lv_event_cb_t onBack);
void Ui_UpdateHeader(const UiHeader &h, const AppState &s, int64_t now);

// --- Data helpers ---
bool Ui_ClockReady(int64_t now);
void Ui_FormatTime(int64_t t, char *buf, size_t len, const char *fmt);
int Ui_Round(float v);
const lv_img_dsc_t *Ui_WeatherIcon(uint8_t code, bool isDay, bool large);
const char *Ui_WeatherText(uint8_t code, bool isDay);
const char *Ui_KindName(VehicleKind kind);
// Minutes until each departure that has not left yet. Returns how many.
int Ui_Departures(const AppState &s, int route, int64_t now, int minutes[MAX_ETAS_PER_ROUTE]);

// Picks the one thing worth knowing before going out, if any: writes it to buf
// and returns its icon, or returns nullptr when there is nothing to say.
const lv_img_dsc_t *UiNudge_Pick(const WeatherState &w, int64_t now, char *buf, size_t len);

// --- Navigation and screens ---
enum UiPage { PAGE_HOME, PAGE_WEATHER, PAGE_TRANSPORT, PAGE_LINE, PAGE_SETUP, PAGE_COUNT };
void Ui_Show(UiPage page);

lv_obj_t *UiHome_Build();
void UiHome_Update(const AppState &s, int64_t now);
lv_obj_t *UiWeather_Build();
void UiWeather_Update(const AppState &s, int64_t now);
lv_obj_t *UiTransport_Build();
void UiTransport_Update(const AppState &s, int64_t now);
lv_obj_t *UiLine_Build();
void UiLine_Update(const AppState &s, int64_t now);
lv_obj_t *UiSetup_Build();
void UiSetup_Update(const AppState &s, int64_t now);
