#include "TimeManager.h"
#include <time.h>

// Standard POSIX TZ string for Europe/Sofia (EET, UTC+2 / EEST UTC+3 DST),
// last Sunday of March 02:00 -> last Sunday of October 03:00.
static const char *kTzInfo = "EET-2EEST,M3.5.0/3,M10.5.0/4";

void Time_Init() {
  setenv("TZ", kTzInfo, 1);
  tzset();
  configTzTime(kTzInfo, "pool.ntp.org", "time.google.com");
}
