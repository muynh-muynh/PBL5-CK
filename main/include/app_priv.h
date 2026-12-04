#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/* Default warm altar light (Amber-Gold 35 deg, 85% sat, 40% brightness) */
#define DEFAULT_POWER       true
#define DEFAULT_HUE         35
#define DEFAULT_SATURATION  85
#define DEFAULT_BRIGHTNESS  40

void app_driver_init(void);
int app_driver_set_state(bool state);
bool app_driver_get_state(void);

esp_err_t app_light_set_power(bool power);
esp_err_t app_light_set_brightness(int brightness);
esp_err_t app_light_set_hue(int hue);
esp_err_t app_light_set_saturation(int saturation);
