#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "iot_button.h"
#include "light_driver.h"
#include "esp_rmaker_utils.h"
#include "esp_diagnostics.h"

#include "app_cloud.h"
#include "app_pm.h"
#include DEVELOPMENT_BOARD
#include "app_priv.h"

static const char *TAG = "app_driver";

#define REBOOT_DELAY 2

static bool g_output_state = DEFAULT_POWER;
static uint16_t g_hue = DEFAULT_HUE;
static uint8_t g_saturation = DEFAULT_SATURATION;
static uint8_t g_brightness = DEFAULT_BRIGHTNESS;

static const uint16_t s_preset_hues[] = {35, 0, 60, 180, 240, 300};
#define NUM_PRESET_HUES (sizeof(s_preset_hues) / sizeof(s_preset_hues[0]))
static size_t s_hue_index = 0;

static void push_btn_cb(void *arg)
{
    (void)arg;
    bool new_state = !g_output_state;
    ESP_LOGI(TAG, "==> [Physical Button Click]: Toggling light %s", new_state ? "ON" : "OFF");
    app_driver_set_state(new_state);
    app_cloud_report_power(g_output_state);
}

static void double_click_cb(void *arg)
{
    (void)arg;
    if (!g_output_state) {
        app_driver_set_state(true);
        app_cloud_report_power(true);
    }
    s_hue_index = (s_hue_index + 1) % NUM_PRESET_HUES;
    g_hue = s_preset_hues[s_hue_index];
    g_saturation = 100;
    ESP_LOGI(TAG, "==> [Physical Button Double Click]: Cycle Hue -> %d", g_hue);
    light_driver_set_hsv(g_hue, g_saturation, g_brightness);
    ESP_DIAG_EVENT("LIGHT_EVENT", "Hue cycled via double-click: Hue=%d, Sat=%d", g_hue, g_saturation);
    app_cloud_report_hsv(g_hue, g_saturation);
}

static void factory_reset_trigger(void *arg)
{
    (void)arg;
    ESP_LOGW(TAG, "==> [Physical Button Long Press]: Factory Reset in %d seconds...", REBOOT_DELAY);
    light_driver_blink_start(255, 0, 0);
    esp_rmaker_factory_reset(0, REBOOT_DELAY);
}

void app_driver_init(void)
{
    button_config_t btn_cfg = {
        .type = BUTTON_TYPE_GPIO,
        .gpio_button_config = {
            .gpio_num     = LIGHT_BUTTON_GPIO,
            .active_level = LIGHT_BUTTON_ACTIVE_LEVEL,
        },
    };
    button_handle_t btn_handle = iot_button_create(&btn_cfg);
    if (btn_handle) {
        iot_button_register_cb(btn_handle, BUTTON_SINGLE_CLICK, push_btn_cb);
        iot_button_register_cb(btn_handle, BUTTON_DOUBLE_CLICK, double_click_cb);
        iot_button_register_cb(btn_handle, BUTTON_LONG_PRESS_START, factory_reset_trigger);
    }

    ESP_LOGI(TAG, "Initializing WS2812B Hardware SPI2 DMA (GPIO %d, %d LEDs)...",
             LIGHT_WS2818_GPIO, LIGHT_WS2818_NUM_LEDS);
    light_driver_config_t driver_config = {
        .gpio_ws2812 = LIGHT_WS2818_GPIO,
        .num_leds    = LIGHT_WS2818_NUM_LEDS,
    };
    ESP_ERROR_CHECK(light_driver_init(&driver_config));

    app_driver_set_state(g_output_state);
}

int IRAM_ATTR app_driver_set_state(bool state)
{
    g_output_state = state;
    if (g_output_state) {
        app_pm_lock_acquire();
        light_driver_set_hsv(g_hue, g_saturation, g_brightness);
        ESP_LOGI(TAG, "Light ON (HSV: %d, %d, %d)", g_hue, g_saturation, g_brightness);
        ESP_DIAG_EVENT("LIGHT_EVENT", "Light turned ON (HSV: %d, %d, %d)", g_hue, g_saturation, g_brightness);
    } else {
        light_driver_set_switch(false);
        app_pm_lock_release();
        ESP_LOGI(TAG, "Light OFF (PM lock released, Light-sleep eligible)");
        ESP_DIAG_EVENT("LIGHT_EVENT", "Light turned OFF");
    }
    return ESP_OK;
}

bool app_driver_get_state(void)
{
    return g_output_state;
}

esp_err_t app_light_set_power(bool power)
{
    return app_driver_set_state(power);
}

esp_err_t app_light_set_brightness(int brightness)
{
    g_brightness = (uint8_t)brightness;
    if (g_output_state) {
        light_driver_set_hsv(g_hue, g_saturation, g_brightness);
    }
    ESP_DIAG_EVENT("LIGHT_EVENT", "Brightness set to %d", g_brightness);
    return ESP_OK;
}

esp_err_t app_light_set_hue(int hue)
{
    g_hue = (uint16_t)hue;
    if (g_output_state) {
        light_driver_set_hsv(g_hue, g_saturation, g_brightness);
    }
    ESP_DIAG_EVENT("LIGHT_EVENT", "Hue set to %d", g_hue);
    return ESP_OK;
}

esp_err_t app_light_set_saturation(int saturation)
{
    g_saturation = (uint8_t)saturation;
    if (g_output_state) {
        light_driver_set_hsv(g_hue, g_saturation, g_brightness);
    }
    ESP_DIAG_EVENT("LIGHT_EVENT", "Saturation set to %d", g_saturation);
    return ESP_OK;
}
