#include "Ui.h"
#include <initializer_list>

// From Display_ST7789.h, declared here so the UI also builds off-device (tools/preview).
extern uint8_t LCD_Backlight;
void Set_Backlight(uint8_t Light);

lv_style_t st_screen, st_card, st_pressed, st_muted, st_accent, st_rain, st_track, st_fill, st_shadow;

struct Palette {
  uint32_t bg, card, pressed, text, muted, accent, rain, track;
  uint8_t backlight; // %
};
static const Palette kDay = {0xF8ECDC, 0xFFFAF2, 0xF1DFC8, 0x43302A, 0x8A7364, 0xC85A36, 0x2F7DB8, 0xEBDBC6, 75};
static const Palette kNight = {0x1C1722, 0x2D2535, 0x40344A, 0xF7EBDC, 0xB3A1AE, 0xF3A65E, 0x7FBDEB, 0x463A50, 30};

static void setBacklight(void *var, int32_t v) {
  (void)var;
  Set_Backlight((uint8_t)v);
}

void UiTheme_Init() {
  for (lv_style_t *s : {&st_screen, &st_card, &st_pressed, &st_muted, &st_accent, &st_rain, &st_track, &st_fill, &st_shadow}) {
    lv_style_init(s);
  }
  lv_style_set_bg_opa(&st_screen, LV_OPA_COVER);
  lv_style_set_bg_opa(&st_card, LV_OPA_COVER);
  lv_style_set_radius(&st_card, 16);
  lv_style_set_bg_opa(&st_track, LV_OPA_COVER);
  lv_style_set_radius(&st_track, LV_RADIUS_CIRCLE);
  lv_style_set_bg_opa(&st_fill, LV_OPA_COVER);
  lv_style_set_radius(&st_fill, LV_RADIUS_CIRCLE);
}

static void setTint(lv_style_t *style, uint32_t hex) {
  lv_style_set_text_color(style, lv_color_hex(hex));
  lv_style_set_img_recolor(style, lv_color_hex(hex)); // tints the alpha-only icons
  lv_style_set_img_recolor_opa(style, LV_OPA_COVER);
}

static bool s_night = false;
bool UiTheme_IsNight() { return s_night; }

void UiTheme_Set(bool night) {
  s_night = night;
  const Palette &p = night ? kNight : kDay;
  lv_style_set_bg_color(&st_screen, lv_color_hex(p.bg));
  lv_style_set_text_color(&st_screen, lv_color_hex(p.text));
  lv_style_set_bg_color(&st_card, lv_color_hex(p.card));
  lv_style_set_bg_color(&st_pressed, lv_color_hex(p.pressed));
  lv_style_set_bg_color(&st_track, lv_color_hex(p.track));
  lv_style_set_bg_color(&st_fill, lv_color_hex(p.accent));
  setTint(&st_shadow, p.track);
  setTint(&st_muted, p.muted);
  setTint(&st_accent, p.accent);
  setTint(&st_rain, p.rain);
  lv_obj_report_style_change(nullptr);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, &st_screen); // any stable pointer, so a new fade replaces the old
  lv_anim_set_exec_cb(&a, setBacklight);
  lv_anim_set_values(&a, LCD_Backlight, p.backlight);
  lv_anim_set_time(&a, 1500);
  lv_anim_start(&a);
  LCD_Backlight = p.backlight;
}
