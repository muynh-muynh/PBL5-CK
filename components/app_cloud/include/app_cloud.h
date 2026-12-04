#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Callbacks invoked by Cloud / Local Control / Schedule commands.
 */
typedef struct {
    esp_err_t (*set_power)(bool power);
    esp_err_t (*set_brightness)(int brightness);
    esp_err_t (*set_hue)(int hue);
    esp_err_t (*set_saturation)(int saturation);
} app_cloud_callbacks_t;

/**
 * @brief Initial device state reported to RainMaker Cloud on boot.
 */
typedef struct {
    const char *device_name;
    bool default_power;
    int default_brightness;
    int default_hue;
    int default_saturation;
    app_cloud_callbacks_t callbacks;
} app_cloud_config_t;

/**
 * @brief Initialize ESP RainMaker Node, Lightbulb device (Cloud + Local Control +
 *        Google Home/Assistant standard types), Time Sync, Schedules, and System Service.
 */
esp_err_t app_cloud_init(const app_cloud_config_t *config);

/**
 * @brief Start the ESP RainMaker Agent (MQTT Cloud + Local Control HTTP/mDNS).
 */
esp_err_t app_cloud_start(void);

/**
 * @brief Report local physical power state change to RainMaker Cloud.
 */
esp_err_t app_cloud_report_power(bool power);

/**
 * @brief Report local physical HSV color change to RainMaker Cloud.
 */
esp_err_t app_cloud_report_hsv(uint16_t hue, uint8_t saturation);

#ifdef __cplusplus
}
#endif
