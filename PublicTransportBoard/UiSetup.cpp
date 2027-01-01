// Setup: shows a QR code that opens the settings page on a phone.
#include "Ui.h"
#include "SetupServer.h"
#include <stdio.h>
#include <string.h>

#define QR_SIZE 132

static UiHeader s_header;
static lv_obj_t *s_qrCard, *s_qr, *s_church, *s_title, *s_text;
static char s_qrText[80];

static void goHome(lv_event_t *) { Ui_Show(PAGE_HOME); }

lv_obj_t *UiSetup_Build() {
  lv_obj_t *scr = Ui_Screen();
  s_header = Ui_Header(scr, &ui_icon_home, "Setup", goHome);

  lv_obj_t *card = Ui_Card(scr, 8, 42, 304, 190);
  s_qrCard = Ui_Box(card, 14, 21, QR_SIZE + 16, QR_SIZE + 16); // always white, so phones can read it at night
  lv_obj_set_style_bg_color(s_qrCard, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(s_qrCard, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(s_qrCard, 10, 0);
  s_qr = lv_qrcode_create(s_qrCard, QR_SIZE, lv_color_black(), lv_color_white());
  lv_obj_center(s_qr);

  s_church = Ui_Icon(card, &ui_cathedral); // stands in while there is no code to show
  lv_obj_align(s_church, LV_ALIGN_LEFT_MID, 12, 0);

  s_title = Ui_Label(card, &ui_font_16);
  lv_obj_set_width(s_title, 126);
  lv_obj_set_pos(s_title, 172, 20);
  s_text = Ui_Label(card, &ui_font_13, &st_muted);
  lv_obj_set_width(s_text, 126);
  lv_obj_set_pos(s_text, 172, 66);
  return scr;
}

static void showQr(const char *text) {
  Ui_SetHidden(s_qrCard, text[0] == '\0');
  Ui_SetHidden(s_church, text[0] != '\0');
  if (text[0] == '\0' || strcmp(text, s_qrText) == 0) return;
  snprintf(s_qrText, sizeof(s_qrText), "%s", text);
  lv_qrcode_update(s_qr, s_qrText, strlen(s_qrText));
}

void UiSetup_Update(const AppState &s, int64_t now) {
  Ui_UpdateHeader(s_header, s, now);
  const SetupState &st = s.setup;
  const char *address = st.url + (strncmp(st.url, "http://", 7) == 0 ? 7 : 0);
  char wifi[80];
  switch (st.mode) {
    case SETUP_LAN:
      showQr(st.url);
      Ui_SetText(s_title, "Scan with\nyour phone");
      Ui_SetText(s_text, "On the same WiFi, or open\n" SETUP_HOSTNAME ".local\n%s", address);
      break;
    case SETUP_HOTSPOT:
      if (st.phoneJoined) {
        showQr(st.url);
        Ui_SetText(s_title, "Connected!");
        Ui_SetText(s_text, "If no page opens, scan this or open\n%s", address);
      } else {
        snprintf(wifi, sizeof(wifi), "WIFI:T:WPA;S:" SETUP_HOTSPOT_NAME ";P:%s;;", st.hotspotPass);
        showQr(wifi);
        Ui_SetText(s_title, "Scan to join\nmy hotspot");
        Ui_SetText(s_text, SETUP_HOTSPOT_NAME "\nPassword:\n%s", st.hotspotPass);
      }
      break;
    case SETUP_SAVED:
      showQr("");
      Ui_SetText(s_title, "Saved!");
      Ui_SetText(s_text, "Restarting…");
      break;
    default:
      showQr("");
      Ui_SetText(s_title, "One moment…");
      Ui_SetText(s_text, "%s", "");
  }
  // Nobody came: close, so the page does not stay reachable.
  if (lv_disp_get_inactive_time(nullptr) > 15 * 60 * 1000) Ui_Show(PAGE_HOME);
}
