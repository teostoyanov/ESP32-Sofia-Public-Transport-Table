// The one-line heads-up on the home screen, drawn from the forecast.
#include "Ui.h"
#include <stdio.h>

static bool isStorm(uint8_t c) { return c >= 95; }
static bool isIce(uint8_t c) { return c == 56 || c == 57 || c == 66 || c == 67; }
static bool isSnow(uint8_t c) { return (c >= 71 && c <= 77) || c == 85 || c == 86; }
static bool isRain(uint8_t c) { return (c >= 51 && c <= 65 && !isIce(c)) || (c >= 80 && c <= 82); }
static bool isWet(uint8_t c) { return isStorm(c) || isIce(c) || isSnow(c) || isRain(c); }

// First upcoming hour with the given weather that is likely enough to mention.
static const WeatherHour *findHour(const WeatherState &w, int64_t now, bool (*match)(uint8_t)) {
  for (int i = 0; i < w.hourCount; i++) {
    const WeatherHour &h = w.hours[i];
    if (h.time > now && match(h.code) && h.rainChance >= 40) return &h;
  }
  return nullptr;
}

const lv_img_dsc_t *UiNudge_Pick(const WeatherState &w, int64_t now, char *buf, size_t len) {
  if (!w.valid || now - w.updatedAt > 3 * 3600) return nullptr; // too old to give advice
  char t[8];

  // Already wet: the useful news is when it stops.
  if (isWet(w.code)) {
    for (int i = 0; i < w.hourCount; i++) {
      const WeatherHour &h = w.hours[i];
      if (h.time <= now || isWet(h.code)) continue;
      Ui_FormatTime(h.time, t, sizeof(t), "%H:%M");
      snprintf(buf, len, "%s should stop around %s", isSnow(w.code) ? "Snow" : "Rain", t);
      return Ui_WeatherIcon(3, true, false);
    }
    snprintf(buf, len, "%s", isSnow(w.code) ? "Snowy for hours, wrap up warm" : "Wet for hours, take an umbrella");
    return Ui_WeatherIcon(w.code, w.isDay, false);
  }

  static const struct { bool (*match)(uint8_t); const char *text; } kComing[] = {
      {isStorm, "Storm around %s, stay close"},
      {isIce, "Careful! Icy rain from %s"},
      {isSnow, "Snow around %s, wrap up"},
      {isRain, "Umbrella! Rain around %s"},
  };
  for (const auto &c : kComing) {
    const WeatherHour *h = findHour(w, now, c.match);
    if (!h) continue;
    Ui_FormatTime(h->time, t, sizeof(t), "%H:%M");
    snprintf(buf, len, c.text, t);
    return Ui_WeatherIcon(h->code, h->isDay, false);
  }

  if (w.windKmh >= 40) {
    snprintf(buf, len, "Strong wind, %d km/h", Ui_Round(w.windKmh));
    return &ui_wx_wind_30;
  }
  if (w.temp > 0.5f) {
    for (int i = 0; i < w.hourCount; i++) {
      if (w.hours[i].time <= now || w.hours[i].temp > 0) continue;
      Ui_FormatTime(w.hours[i].time, t, sizeof(t), "%H:%M");
      snprintf(buf, len, "Freezing from about %s", t);
      return &ui_wx_cold_30;
    }
  }

  for (int i = 0; i < w.dayCount; i++) {
    const WeatherDay &d = w.days[i];
    if (now < d.time || now >= d.time + 86400) continue;
    if (d.high >= 33 && now < d.sunset - 3 * 3600) {
      snprintf(buf, len, "Hot today, up to %d°. Drink water!", Ui_Round(d.high));
      return &ui_wx_clear_day_30;
    }
    if (i + 1 == w.dayCount) break;
    float change = w.days[i + 1].high - d.high;
    if (change <= -6 || change >= 6) {
      snprintf(buf, len, "%s tomorrow, up to %d°", change < 0 ? "Much colder" : "Much warmer", Ui_Round(w.days[i + 1].high));
      return change < 0 ? &ui_wx_cold_30 : &ui_wx_clear_day_30;
    }
    break;
  }
  return nullptr;
}
