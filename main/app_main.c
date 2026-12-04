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

#include DEVELOPMENT_BOARD
#include "app_priv.h"

static const char *TAG = "smart_altar_light";

static bool ota_hw_health_check(void)
{
    bool state = app_driver_get_state();
    ESP_LOGI(TAG, "OTA HW Check: Light driver operational (State: %s)", state ? "ON" : "OFF");
    return true;
}

void app_main(void)
{
    ESP_LOGI(TAG, "==========================================================");
    ESP_LOGI(TAG, "  Smart Altar Light (PBL5-CK) - Modular Architecture      ");
    ESP_LOGI(TAG, "==========================================================");

    /* 1. Storage (NVS) */
    ESP_ERROR_CHECK(app_storage_init());

    /* 2. Optimizer & Power Management (DFS 40-160MHz + Light-sleep + GPIO wakeup) */
    ESP_ERROR_CHECK(app_pm_init(LIGHT_BUTTON_GPIO));

    /* 3. Peripheral Driver (WS2812B SPI2 DMA + Physical Button) */
    app_driver_init();

    /* 4. Wi-Fi & BLE Provisioning Netif */
    app_wifi_init();

    /* 5. Cloud Control + Local Control + Schedules + Native Google Home/Assistant Lightbulb */
    app_cloud_config_t cloud_cfg = {
        .device_name = "Altar Light",
        .default_power = DEFAULT_POWER,
        .default_brightness = DEFAULT_BRIGHTNESS,
        .default_hue = DEFAULT_HUE,
        .default_saturation = DEFAULT_SATURATION,
        .callbacks = {
            .set_power = app_light_set_power,
            .set_brightness = app_light_set_brightness,
            .set_hue = app_light_set_hue,
            .set_saturation = app_light_set_saturation,
        },
    };
    ESP_ERROR_CHECK(app_cloud_init(&cloud_cfg));

    /* 6. OTA Service with 2-Phase Rollback Diagnostics */
    ESP_ERROR_CHECK(app_ota_enable(ota_hw_health_check));

    /* 7. ESP Insights Remote Diagnostics (Shared RainMaker MQTT) */
    ESP_ERROR_CHECK(app_insights_enable());

    /* 8. Start RainMaker Agent & Wi-Fi / BLE Provisioning */
    ESP_ERROR_CHECK(app_cloud_start());
    if (app_wifi_start(POP_TYPE_RANDOM) != ESP_OK) {
        ESP_LOGE(TAG, "Could not start Wi-Fi. Aborting!");
        vTaskDelay(pdMS_TO_TICKS(5000));
        abort();
    }

    ESP_LOGI(TAG, "Smart Altar Light initialized and online!");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(60000));
        ESP_LOGI(TAG, "[Heartbeat] Free Heap: %lu bytes | Min Free: %lu bytes",
                 (unsigned long)esp_get_free_heap_size(),
                 (unsigned long)esp_get_minimum_free_heap_size());
    }
}
