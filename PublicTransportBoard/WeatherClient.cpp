#include "WeatherClient.h"
#include "AppState.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

// Change latitude/longitude here for another city.
static const char *kUrl =
    "https://api.open-meteo.com/v1/forecast?latitude=42.6977&longitude=23.3219"
    "&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,wind_speed_10m"
    "&hourly=temperature_2m,precipitation_probability,weather_code,is_day"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset"
    "&timezone=Europe%2FSofia&timeformat=unixtime&forecast_days=7&forecast_hours=12";

bool Weather_Poll() {
  if (WiFi.status() != WL_CONNECTED) return false;

  WiFiClientSecure client;
  client.setInsecure(); // public, non-sensitive data; avoids brittle cert pinning
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(10000);
  if (!http.begin(client, kUrl)) return false;

  int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("[Weather] HTTP error %d\n", status);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  JsonObject cur = doc["current"], hourly = doc["hourly"], daily = doc["daily"];
  if (err || cur["temperature_2m"].isNull() || daily["time"].size() == 0) {
    Serial.printf("[Weather] bad response: %s\n", err.c_str());
    return false;
  }

  WeatherState w = {};
  w.valid = true;
  w.updatedAt = cur["time"];
  w.temp = cur["temperature_2m"];
  w.feelsLike = cur["apparent_temperature"];
  w.windKmh = cur["wind_speed_10m"];
  w.humidity = cur["relative_humidity_2m"];
  w.code = cur["weather_code"];
  w.isDay = cur["is_day"].as<int>() != 0;

  for (size_t i = 0; i < hourly["time"].size() && i < MAX_WEATHER_HOURS; i++) {
    WeatherHour &h = w.hours[w.hourCount++];
    h.time = hourly["time"][i];
    h.temp = hourly["temperature_2m"][i];
    h.rainChance = hourly["precipitation_probability"][i];
    h.code = hourly["weather_code"][i];
    h.isDay = hourly["is_day"][i].as<int>() != 0;
  }
  for (size_t i = 0; i < daily["time"].size() && i < MAX_WEATHER_DAYS; i++) {
    WeatherDay &d = w.days[w.dayCount++];
    d.time = daily["time"][i];
    d.sunrise = daily["sunrise"][i];
    d.sunset = daily["sunset"][i];
    d.high = daily["temperature_2m_max"][i];
    d.low = daily["temperature_2m_min"][i];
    d.rainChance = daily["precipitation_probability_max"][i];
    d.code = daily["weather_code"][i];
  }

  AppState_Lock();
  g_appState.weather = w;
  AppState_Unlock();
  Serial.printf("[Weather] %.1f C, code %u, %u hours, %u days\n", w.temp, w.code, w.hourCount, w.dayCount);
  return true;
}
