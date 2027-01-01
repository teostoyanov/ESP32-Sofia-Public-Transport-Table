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

#define ROAD_Y 138
#define SPRITE_CX 84

static int spriteRestX() { return SPRITE_CX - lv_obj_get_width(s_sprite) / 2; }

static void setX(void *obj, int32_t x) { lv_obj_set_x((lv_obj_t *)obj, (lv_coord_t)x); }
static void setTranslateY(void *obj, int32_t y) { lv_obj_set_style_translate_y((lv_obj_t *)obj, (lv_coord_t)y, 0); }

static void drive(int from, int to, uint32_t ms, lv_anim_path_cb_t path, lv_anim_ready_cb_t done) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, s_sprite);
  lv_anim_set_exec_cb(&a, setX);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_time(&a, ms);
  lv_anim_set_path_cb(&a, path);
  if (done) lv_anim_set_ready_cb(&a, done);
  lv_anim_start(&a);
}

static void showLine() {
  s_shownLine = s_line;
  const RouteDef &r = g_routes[s_line];
  const lv_img_dsc_t *src = r.kind == VEHICLE_TRAM ? &ui_sprite_tram : &ui_sprite_bus;
  lv_img_set_src(s_sprite, src);
  lv_obj_set_y(s_sprite, ROAD_Y - src->header.h);
  lv_obj_update_layout(s_sprite);
  Ui_SetRouteBadge(s_lineBadge, r);
  Ui_SetText(s_lineDest, "%s", r.destination);
  Ui_SetText(s_lineHeader.title, "%s %s", Ui_KindName(r.kind), r.number);
  for (int i = 0; i < g_routeCount; i++) {
    lv_obj_set_style_bg_opa(lv_obj_get_child(s_dots, i), i == s_line ? LV_OPA_COVER : LV_OPA_30, 0);
  }
  drive(-src->header.w, spriteRestX(), 600, lv_anim_path_ease_out, nullptr);
}

static void nextLineReady(lv_anim_t *) {
  s_shownLine = -1;
  s_line = (s_line + 1) % g_routeCount;
  Ui_Show(PAGE_LINE); // already there: just refreshes with the new line
}

static void onNext(lv_event_t *) {
  if (s_shownLine != s_line) return;
  drive(lv_obj_get_x(s_sprite), UI_W, 300, lv_anim_path_ease_in, nextLineReady);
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
  lv_obj_set_x(Ui_Icon(city, &ui_city_shadow, &st_shadow), -16);
  lv_obj_t *road = Ui_Box(card, 16, ROAD_Y, 272, 4);
  lv_obj_add_style(road, &st_track, 0);
  s_sprite = Ui_Icon(card, &ui_sprite_bus);
  lv_anim_t a; // gentle idle bob, for as long as the screen exists
  lv_anim_init(&a);
  lv_anim_set_var(&a, s_sprite);
  lv_anim_set_exec_cb(&a, setTranslateY);
  lv_anim_set_values(&a, 0, -3);
  lv_anim_set_time(&a, 900);
  lv_anim_set_playback_time(&a, 900);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);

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
  lv_obj_set_style_text_font(s_lineEta, now0 ? &ui_font_30 : &ui_font_54, 0);
  if (n == 0) Ui_SetText(s_lineEta, "–");
  else if (now0) Ui_SetText(s_lineEta, "Now");
  else Ui_SetText(s_lineEta, "%d", mins[0]);
  Ui_SetText(s_lineUnit, "%s", n == 0 ? "" : now0 ? "arriving" : mins[0] == 1 ? "minute" : "minutes");
  lv_obj_align(s_lineEta, LV_ALIGN_TOP_MID, 78, now0 ? 38 : 20);
  lv_obj_align(s_lineUnit, LV_ALIGN_TOP_MID, 78, 88);
  Ui_SetText(s_lineThen, "%s", n == 0 ? (AppState_IsDataStale(s) ? "Live data unavailable" : s.everSucceeded ? "No departures soon" : "Loading…") : later);
}
