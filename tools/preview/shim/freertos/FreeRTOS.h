#pragma once
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0
#define xSemaphoreCreateMutex() nullptr
#define xSemaphoreTake(m, t) ((void)(m))
#define xSemaphoreGive(m) ((void)(m))
