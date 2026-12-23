#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "app_storage.h"
#include "app_wifi.h"
#include "app_pm.h"
#include "app_cloud.h"
#include "app_ota.h"
#include "app_insights.h"
#include "light_driver.h"
#include DEVELOPMENT_BOARD
#include "app_priv.h"

static const char *TAG = "smart_altar_light";
static bool ota_hw_health_check(void) { return light_driver_is_ready(); }

void app_main(void)
{
    ESP_ERROR_CHECK(app_storage_init());
    ESP_ERROR_CHECK(app_pm_init(LIGHT_BUTTON_GPIO));
    app_driver_init();
    app_wifi_init();
    app_driver_state_t state = {0};
    ESP_ERROR_CHECK(app_driver_get_state_snapshot(&state));
    app_cloud_config_t cfg = {
        .device_name = "Altar Light",
        .default_power = state.on,
        .default_brightness = state.brightness,
        .default_hue = state.hue,
        .default_saturation = state.saturation,
        .default_effect = state.effect,
        .default_speed = state.speed,
        .default_auto_off = state.auto_off_min,
        .default_auto_on = state.auto_on_min,
        .default_sync_mode = 0,
        .callbacks = {
            .set_power = app_light_set_power,
            .set_brightness = app_light_set_brightness,
            .set_hue = app_light_set_hue,
            .set_saturation = app_light_set_saturation,
            .set_effect = app_light_set_effect,
            .set_speed = app_light_set_speed,
            .set_auto_off = app_light_set_auto_off,
            .set_auto_on = app_light_set_auto_on,
            .set_sync_mode = app_light_set_sync_mode,
        },
    };
    ESP_ERROR_CHECK(app_cloud_init(&cfg));
    app_driver_sync_init();
    ESP_ERROR_CHECK(app_ota_enable(ota_hw_health_check));
    ESP_ERROR_CHECK(app_insights_enable());
    ESP_ERROR_CHECK(app_cloud_start());
    ESP_ERROR_CHECK(app_wifi_start(POP_TYPE_RANDOM));
    ESP_LOGI(TAG, "Smart Altar Light initialized");
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        app_pm_print_stats();
    }
}
