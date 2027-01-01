// Transport: all lines at a glance, and a close-up of one line with its
// vehicle. Tapping the close-up drives on to the next line.
#include "Ui.h"
#include <stdio.h>
#include <string.h>

// --- All lines ---

static UiHeader s_header;
static lv_obj_t *s_street;
static struct { lv_obj_t *badge, *dest, *then, *eta, *unit; } s_rows[MAX_ROUTES];
static int s_line = 0;

static void goHome(lv_event_t *) { Ui_Show(PAGE_HOME); }

static void openLine(lv_event_t *e) {
  s_line = (int)(intptr_t)lv_event_get_user_data(e);
  Ui_Show(PAGE_LINE);
}

// "then 12, 27 min" from the second departure onwards; empty if there is none.
static void formatLater(char *buf, size_t len, const int *mins, int n) {
  buf[0] = '\0';
  for (int i = 1; i < n; i++) {
    size_t used = strlen(buf);
    snprintf(buf + used, len - used, "%s%d%s", i == 1 ? "then " : ", ", mins[i], i == n - 1 ? " min" : "");
  }
}

lv_obj_t *UiTransport_Build() {
  lv_obj_t *scr = Ui_Screen();
  s_header = Ui_Header(scr, &ui_icon_home, "Departures", goHome);

  s_street = Ui_Street(scr);
  lv_obj_t *list = Ui_Box(scr, 0, 41, UI_W, UI_H - 41);
  lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
  if (g_routeCount == 0) {
    lv_obj_t *empty = Ui_Label(list, &ui_font_16, &st_muted);
    lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(empty, "No lines yet.\nAdd yours with the gear\non the home screen.");
    lv_obj_align(empty, LV_ALIGN_CENTER, 0, -10);
  }
  for (int i = 0; i < g_routeCount; i++) {
    auto &r = s_rows[i];
    lv_obj_t *card = Ui_Card(list, 8, i * 42, 304, 40);
    lv_obj_set_style_radius(card, 14, 0);
    Ui_OnTap(card, openLine, (void *)(intptr_t)i);
    r.badge = Ui_RouteBadge(card);
    lv_obj_align(r.badge, LV_ALIGN_LEFT_MID, 9, 0);
    Ui_SetRouteBadge(r.badge, g_routes[i]);
    r.dest = Ui_Label(card, &ui_font_16);
    lv_label_set_long_mode(r.dest, LV_LABEL_LONG_DOT);
    lv_obj_set_size(r.dest, 150, 22);
    lv_obj_set_pos(r.dest, 65, 0);
    lv_label_set_text(r.dest, g_routes[i].destination);
    r.then = Ui_Label(card, &ui_font_13, &st_muted);
    lv_obj_set_pos(r.then, 65, 19);
    r.unit = Ui_Label(card, &ui_font_13, &st_muted);
    r.eta = Ui_Label(card, &ui_font_22);
  }
  return scr;
}

void UiTransport_Update(const AppState &s, int64_t now) {
  Ui_UpdateHeader(s_header, s, now);
  Ui_SetImage(s_street, Ui_StreetImage());
  for (int i = 0; i < g_routeCount; i++) {
    auto &r = s_rows[i];
    int mins[MAX_ETAS_PER_ROUTE];
    int n = Ui_Departures(s, i, now, mins);
    char later[32];
    formatLater(later, sizeof(later), mins, n);
    bool soon = n > 0 && mins[0] <= 2;
    if (n == 0) {
      Ui_SetText(r.eta, "–");
      Ui_SetText(r.then, "%s", AppState_IsDataStale(s) ? "Live data unavailable" : s.everSucceeded ? "No departures soon" : "Loading…");
    } else {
      if (mins[0] == 0) Ui_SetText(r.eta, "now");
      else Ui_SetText(r.eta, "%d", mins[0]);
      Ui_SetText(r.then, "%s", later[0] ? later : Ui_KindName(g_routes[i].kind));
    }
    Ui_SetText(r.unit, "%s", n > 0 && mins[0] > 0 ? "min" : "");
    lv_obj_remove_style(r.eta, &st_accent, 0);
    if (soon) lv_obj_add_style(r.eta, &st_accent, 0);
    lv_obj_align(r.unit, LV_ALIGN_RIGHT_MID, -12, 3);
    lv_obj_align(r.eta, LV_ALIGN_RIGHT_MID, n > 0 && mins[0] > 0 ? -40 : -12, 0);
  }
}

// --- One line, close up ---

static UiHeader s_lineHeader;
static lv_obj_t *s_sprite, *s_lineBadge, *s_lineDest, *s_lineEta, *s_lineUnit, *s_lineThen, *s_dots;
static int s_shownLine = -1;

static lv_obj_t *s_city, *s_wire;
static bool s_driving, s_leaving, s_doorsOpen;

#define ROAD_Y 138
#define REST_X 14
#define CITY_X -16 // the silhouette is 32 px wider than its frame, so it can slide by 16 either way

enum { FRAME_REST, FRAME_ROLLING, FRAME_SWAY, FRAME_DOORS }; // FRAME_DOORS + 1 is the swayed one

static void setFrame(int frame) {
  Ui_SetImage(s_sprite, &ui_vehicles[g_routes[s_line].kind][UiTheme_IsNight()][frame]);
}

// Moves the vehicle, turning its wheels with the distance covered (so they slow
// down with it) while the city slides the other way.
static void setX(void *, int32_t x) {
  x &= ~1; // stay on the art's 2 px grid
  lv_obj_set_x(s_sprite, x);
  lv_obj_set_x(s_city, LV_CLAMP(CITY_X - 16, CITY_X - (x - REST_X) / 18, CITY_X + 16));
  setFrame((x - REST_X) / 8 % 2 ? FRAME_ROLLING : FRAME_REST);
}

static void drive(int from, int to, uint32_t ms, uint32_t delay, lv_anim_path_cb_t path, lv_anim_ready_cb_t done) {
  s_driving = true;
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, s_sprite);
  lv_anim_set_exec_cb(&a, setX);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_time(&a, ms);
  lv_anim_set_delay(&a, delay);
  lv_anim_set_path_cb(&a, path);
  lv_anim_set_ready_cb(&a, done);
  lv_anim_start(&a);
}

static void onArrived(lv_anim_t *) { s_driving = false; }

static void showLine() {
  s_shownLine = s_line;
  s_leaving = s_doorsOpen = false;
  const RouteDef &r = g_routes[s_line];
  Ui_SetHidden(s_wire, r.kind == VEHICLE_BUS);
  Ui_SetRouteBadge(s_lineBadge, r);
  Ui_SetText(s_lineDest, "%s", r.destination);
  Ui_SetText(s_lineHeader.title, "%s %s", Ui_KindName(r.kind), r.number);
  for (int i = 0; i < g_routeCount; i++) {
    lv_obj_set_style_bg_opa(lv_obj_get_child(s_dots, i), i == s_line ? LV_OPA_COVER : LV_OPA_30, 0);
  }
  drive(-ui_vehicles[0][0][0].header.w, REST_X, 1300, 0, lv_anim_path_ease_out, onArrived);
}

static void nextLineReady(lv_anim_t *) {
  s_shownLine = -1;
  s_line = (s_line + 1) % g_routeCount;
  Ui_Show(PAGE_LINE); // already there: just refreshes with the new line
}

static void onNext(lv_event_t *) {
  if (s_shownLine != s_line || s_leaving) return;
  s_leaving = true;
  // Close the doors first, then pull away.
  drive(lv_obj_get_x(s_sprite), UI_W, 650, s_doorsOpen ? 250 : 0, lv_anim_path_ease_in, nextLineReady);
}

static void goList(lv_event_t *) {
  lv_anim_del(s_sprite, setX);
  s_shownLine = -1; // drive in again next time
  Ui_Show(PAGE_TRANSPORT);
}

lv_obj_t *UiLine_Build() {
  lv_obj_t *scr = Ui_Screen();
  s_lineHeader = Ui_Header(scr, &ui_icon_back, "", goList);

  lv_obj_t *card = Ui_Card(scr, 8, 42, 304, 190);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(card, onNext, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *city = Ui_Box(card, 16, ROAD_Y - 68, 272, 68);
  s_city = Ui_Icon(city, &ui_city_shadow, &st_shadow);
  lv_obj_set_x(s_city, CITY_X);
  lv_obj_t *road = Ui_Box(card, 16, ROAD_Y, 272, 4);
  lv_obj_add_style(road, &st_track, 0);
  s_wire = Ui_Box(card, 16, ROAD_Y - 60, 272, 2);
  lv_obj_add_style(s_wire, &st_track, 0);
  s_sprite = Ui_Icon(card, &ui_vehicles[0][0][0]);
  lv_obj_set_y(s_sprite, ROAD_Y - ui_vehicles[0][0][0].header.h);

  s_lineEta = Ui_Label(card, &ui_font_54);
  s_lineUnit = Ui_Label(card, &ui_font_16, &st_muted);
  s_lineBadge = Ui_RouteBadge(card);
  lv_obj_set_pos(s_lineBadge, 14, 151);
  s_lineDest = Ui_Label(card, &ui_font_16);
  lv_obj_set_pos(s_lineDest, 70, 147);
  s_lineThen = Ui_Label(card, &ui_font_13, &st_muted);
  lv_obj_set_pos(s_lineThen, 70, 167);

  s_dots = Ui_Box(card, 0, 0, g_routeCount * 11, 6);
  lv_obj_align(s_dots, LV_ALIGN_BOTTOM_RIGHT, -12, -22);
  for (int i = 0; i < g_routeCount; i++) {
    lv_obj_add_style(Ui_Box(s_dots, i * 11, 0, 6, 6), &st_fill, 0);
  }
  return scr;
}

void UiLine_Update(const AppState &s, int64_t now) {
  Ui_UpdateHeader(s_lineHeader, s, now);
  if (s_shownLine != s_line) showLine();

  int mins[MAX_ETAS_PER_ROUTE];
  int n = Ui_Departures(s, s_line, now, mins);
  char later[32];
  formatLater(later, sizeof(later), mins, n);
  bool now0 = n > 0 && mins[0] == 0;
  if (!s_driving) { // standing at the stop: a slow sway, and open doors when it is here
    static uint32_t ticks;
    int sway = ++ticks / 2 % 2;
    s_doorsOpen = now0;
    setFrame(now0 ? FRAME_DOORS + sway : sway ? FRAME_SWAY : FRAME_REST);
  }
  lv_obj_set_style_text_font(s_lineEta, now0 ? &ui_font_30 : &ui_font_54, 0);
  if (n == 0) Ui_SetText(s_lineEta, "–");
  else if (now0) Ui_SetText(s_lineEta, "Now");
  else Ui_SetText(s_lineEta, "%d", mins[0]);
  Ui_SetText(s_lineUnit, "%s", n == 0 ? "" : now0 ? "arriving" : mins[0] == 1 ? "minute" : "minutes");
  lv_obj_align(s_lineEta, LV_ALIGN_TOP_MID, 78, now0 ? 36 : 14);
  lv_obj_align(s_lineUnit, LV_ALIGN_TOP_MID, 78, 86);
  Ui_SetText(s_lineThen, "%s", n == 0 ? (AppState_IsDataStale(s) ? "Live data unavailable" : s.everSucceeded ? "No departures soon" : "Loading…") : later);
}
