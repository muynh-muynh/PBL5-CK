#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#define DEFAULT_POWER true
#define DEFAULT_HUE 35
#define DEFAULT_SATURATION 85
#define DEFAULT_BRIGHTNESS 40
#define DEFAULT_EFFECT 0
#define DEFAULT_SPEED 5
#define DEFAULT_AUTO_OFF_MIN 0

typedef struct {
    bool on;
    uint16_t hue;
    uint8_t saturation;
    uint8_t brightness;
    uint8_t effect;
    uint8_t speed;
    uint16_t auto_off_min;
} app_driver_state_t;

void app_driver_init(void);
esp_err_t app_driver_set_state(bool state);
bool app_driver_get_state(void);
esp_err_t app_light_set_power(bool power);
esp_err_t app_light_set_brightness(int brightness);
esp_err_t app_light_set_hue(int hue);
esp_err_t app_light_set_saturation(int saturation);
esp_err_t app_light_set_effect(int effect);
esp_err_t app_light_set_speed(int speed);
esp_err_t app_light_set_auto_off(int minutes);
esp_err_t app_driver_get_state_snapshot(app_driver_state_t *state);
