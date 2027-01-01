#pragma once
#include <Arduino.h>

// NTP sync over WiFi, Europe/Sofia timezone (EET/EEST, DST-aware). Call after
// WiFi.mode(). Until the first sync, time() counts up from 1970.
void Time_Init();
