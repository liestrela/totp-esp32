#include "esp_log.h"

#include "freertos/FreeRTOS.h"

#define TASK_DELAY(ms) vTaskDelay(ms / portTICK_PERIOD_MS)
#define MAX(a,b) ((a>b)?(a):(b))
#define MIN(a,b) ((a<b)?(a):(b))

#define LOG(msg) ESP_LOGI("TOTP", msg)
