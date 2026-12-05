#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    esp_err_t (*set_power)(bool power);
    esp_err_t (*set_brightness)(int brightness);
    esp_err_t (*set_hue)(int hue);
    esp_err_t (*set_saturation)(int saturation);
    esp_err_t (*set_effect)(int effect);
    esp_err_t (*set_speed)(int speed);
    esp_err_t (*set_auto_off)(int minutes);
} app_cloud_callbacks_t;

typedef struct {
    const char *device_name;
    bool default_power;
    int default_brightness;
    int default_hue;
    int default_saturation;
    int default_effect;
    int default_speed;
    int default_auto_off;
    app_cloud_callbacks_t callbacks;
} app_cloud_config_t;

esp_err_t app_cloud_init(const app_cloud_config_t *config);
esp_err_t app_cloud_start(void);
esp_err_t app_cloud_report_power(bool power);
esp_err_t app_cloud_report_brightness(int brightness);
esp_err_t app_cloud_report_hsv(uint16_t hue, uint8_t saturation);
esp_err_t app_cloud_report_effect(int effect);
esp_err_t app_cloud_report_auto_off(int minutes);

#ifdef __cplusplus
}
#endif
