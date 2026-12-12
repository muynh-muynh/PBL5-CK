#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "iot_button.h"
#include "light_driver.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_system_ctrl.h"
#include "esp_diagnostics.h"
#include "app_cloud.h"
#include "app_pm.h"
#include "app_storage.h"
#include DEVELOPMENT_BOARD
#include "app_priv.h"

static const char *TAG = "app_driver";
static bool g_output_state;
static uint16_t g_hue;
static uint8_t g_saturation;
static uint8_t g_brightness;
static light_effect_t g_effect;
static uint8_t g_speed;
static uint16_t g_auto_off_min;
static uint8_t s_preset;
static esp_timer_handle_t s_auto_off_timer;
static esp_timer_handle_t s_pm_release_timer;
static esp_timer_handle_t s_app_save_timer;
static bool s_app_dirty;

typedef struct {
    uint16_t version;
    uint16_t size;
    uint8_t effect;
    uint8_t speed;
    uint16_t auto_off_min;
    uint8_t preset;
} app_cfg_store_t;

#define APP_CFG_KEY "app_cfg"
#define APP_CFG_VERSION 1U
#define APP_CFG_SAVE_DELAY_US 2000000ULL

static const struct { light_effect_t fx; uint16_t h; uint8_t s; uint8_t b; uint8_t speed; } s_presets[] = {
    {LIGHT_FX_CANDLE, 30, 90, 45, 5},
    {LIGHT_FX_HALO, 45, 80, 50, 3},
    {LIGHT_FX_STATIC, 36, 20, 80, 5},
    {LIGHT_FX_STATIC, 30, 90, 12, 5},
};

static void app_cfg_save_cb(void *arg)
{
    (void)arg;
    app_cfg_store_t cfg = {APP_CFG_VERSION, sizeof(app_cfg_store_t), (uint8_t)g_effect, g_speed, g_auto_off_min, s_preset};
    if (s_app_dirty && app_storage_set(APP_CFG_KEY, &cfg, sizeof(cfg)) == ESP_OK) {
        s_app_dirty = false;
    }
}

static void mark_app_cfg_dirty(void)
{
    s_app_dirty = true;
    if (s_app_save_timer) {
        esp_timer_stop(s_app_save_timer);
        esp_timer_start_once(s_app_save_timer, APP_CFG_SAVE_DELAY_US);
    }
}

static void auto_off_cb(void *arg)
{
    (void)arg;
    if (g_output_state) {
        app_driver_set_state(false);
        app_cloud_report_power(false);
        app_cloud_report_auto_off(0);
    }
}

static void release_pm_cb(void *arg)
{
    (void)arg;
    app_pm_lock_release();
}

static void arm_auto_off(void)
{
    if (!s_auto_off_timer || g_auto_off_min == 0 || !g_output_state) return;
    esp_timer_stop(s_auto_off_timer);
    esp_timer_start_once(s_auto_off_timer, (uint64_t)g_auto_off_min * 60ULL * 1000000ULL);
}

static void single_click_cb(void *arg)
{
    (void)arg;
    app_driver_set_state(!g_output_state);
    app_cloud_report_power(g_output_state);
}

static void double_click_cb(void *arg)
{
    (void)arg;
    s_preset = (uint8_t)((s_preset + 1U) % 4U);
    mark_app_cfg_dirty();
    g_hue = s_presets[s_preset].h;
    g_saturation = s_presets[s_preset].s;
    g_brightness = s_presets[s_preset].b;
    g_effect = s_presets[s_preset].fx;
    g_speed = s_presets[s_preset].speed;
    light_driver_set_effect(g_effect);
    light_driver_set_speed(g_speed);
    light_driver_set_hsv(g_hue, g_saturation, g_brightness);
    if (!g_output_state) app_driver_set_state(true);
    app_cloud_report_power(true);
    app_cloud_report_brightness(g_brightness);
    app_cloud_report_hsv(g_hue, g_saturation);
    app_cloud_report_effect(g_effect);
    ESP_DIAG_EVENT("LIGHT_EVENT", "Preset changed: %u", s_preset);
}

static void repeat_click_cb(void *arg)
{
    button_handle_t btn = (button_handle_t)arg;
    uint8_t repeat = iot_button_get_repeat(btn);
    if (repeat >= 3) {
        static const uint8_t levels[] = {20, 50, 80, 100};
        g_brightness = levels[(repeat - 3U) % 4U];
        light_driver_set_brightness(g_brightness);
        app_cloud_report_brightness(g_brightness);
        ESP_DIAG_EVENT("LIGHT_EVENT", "Brightness cycle: %u", g_brightness);
    }
}

static void factory_reset_start_cb(void *arg)
{
    (void)arg;
    ESP_LOGW(TAG, "Factory reset hold threshold reached");
    light_driver_status_effect_start(255, 0, 0);
    esp_rmaker_factory_reset(0, 2);
}

void app_driver_init(void)
{
    button_config_t cfg = {.type = BUTTON_TYPE_GPIO, .gpio_button_config = {.gpio_num = LIGHT_BUTTON_GPIO, .active_level = LIGHT_BUTTON_ACTIVE_LEVEL}};
    button_handle_t btn = iot_button_create(&cfg);
    if (btn) {
        iot_button_register_cb(btn, BUTTON_SINGLE_CLICK, single_click_cb);
        iot_button_register_cb(btn, BUTTON_DOUBLE_CLICK, double_click_cb);
        iot_button_register_cb(btn, BUTTON_PRESS_REPEAT, repeat_click_cb);
        iot_button_register_cb(btn, BUTTON_LONG_PRESS_START, factory_reset_start_cb);
    }
    light_driver_config_t driver_cfg = {
        .gpio_ws2812 = LIGHT_WS2818_GPIO,
        .gpio_ws2812_mirror = LIGHT_WS2818_GPIO_2,
        .num_leds = LIGHT_WS2818_NUM_LEDS,
        .max_brightness_pct = LIGHT_MAX_BRIGHTNESS_PCT,
        .ring_start_offset = LIGHT_RING_START_OFFSET,
        .ring_reverse = LIGHT_RING_REVERSE,
        .fade_period_ms = 400,
        .blink_period_ms = 1000,
    };
    ESP_ERROR_CHECK(light_driver_init(&driver_cfg));
    g_output_state = light_driver_get_switch();
    g_hue = light_driver_get_hue();
    g_saturation = light_driver_get_saturation();
    g_brightness = light_driver_get_brightness();
    g_effect = light_driver_get_effect();
    g_speed = light_driver_get_speed();
    app_cfg_store_t stored = {0};
    if (app_storage_get(APP_CFG_KEY, &stored, sizeof(stored)) == ESP_OK &&
        stored.version == APP_CFG_VERSION && stored.size == sizeof(app_cfg_store_t)) {
        g_effect = (light_effect_t)(stored.effect <= LIGHT_FX_BREATH ? stored.effect : LIGHT_FX_STATIC);
        g_speed = (stored.speed >= 1 && stored.speed <= 10) ? stored.speed : 5;
        g_auto_off_min = (stored.auto_off_min <= 240 && stored.auto_off_min % 15 == 0) ? stored.auto_off_min : 0;
        s_preset = stored.preset % 4;
    }
    esp_timer_create_args_t args = {.callback = app_cfg_save_cb, .name = "app_cfg_save"};
    esp_timer_create(&args, &s_app_save_timer);
    if (g_output_state) app_pm_lock_acquire();
    args.callback = auto_off_cb; args.name = "auto_off";
    esp_timer_create(&args, &s_auto_off_timer);
    args.callback = release_pm_cb; args.name = "pm_release";
    esp_timer_create(&args, &s_pm_release_timer);
    arm_auto_off();
}

esp_err_t app_driver_set_state(bool state)
{
    if (g_output_state == state) {
        if (state) arm_auto_off();
        return ESP_OK;
    }
    g_output_state = state;
    if (state) {
        if (s_pm_release_timer) esp_timer_stop(s_pm_release_timer);
        app_pm_lock_acquire();
        light_driver_set_effect(g_effect);
        light_driver_set_hsv(g_hue, g_saturation, g_brightness);
        esp_err_t err = light_driver_set_switch(true);
        if (err != ESP_OK) return err;
        arm_auto_off();
    } else {
        if (s_auto_off_timer) esp_timer_stop(s_auto_off_timer);
        esp_err_t err = light_driver_set_switch(false);
        if (err != ESP_OK) return err;
        if (s_pm_release_timer) {
            esp_timer_stop(s_pm_release_timer);
            esp_timer_start_once(s_pm_release_timer, 850000);
        }
    }
    return ESP_OK;
}

bool app_driver_get_state(void) { return g_output_state; }

esp_err_t app_driver_get_state_snapshot(app_driver_state_t *state)
{
    if (!state) return ESP_ERR_INVALID_ARG;
    state->on = g_output_state; state->hue = g_hue; state->saturation = g_saturation;
    state->brightness = g_brightness; state->effect = (uint8_t)g_effect; state->speed = g_speed; state->auto_off_min = g_auto_off_min;
    return ESP_OK;
}

esp_err_t app_light_set_power(bool power) { return app_driver_set_state(power); }
esp_err_t app_light_set_brightness(int brightness) { if (brightness < 0 || brightness > 100) return ESP_ERR_INVALID_ARG; g_brightness = (uint8_t)brightness; return light_driver_set_brightness(g_brightness); }
esp_err_t app_light_set_hue(int hue) { if (hue < 0 || hue > 360) return ESP_ERR_INVALID_ARG; g_hue = (uint16_t)hue; return light_driver_set_hue(g_hue); }
esp_err_t app_light_set_saturation(int saturation) { if (saturation < 0 || saturation > 100) return ESP_ERR_INVALID_ARG; g_saturation = (uint8_t)saturation; return light_driver_set_saturation(g_saturation); }
esp_err_t app_light_set_effect(int effect) { if (effect < 0 || effect > 3) return ESP_ERR_INVALID_ARG; g_effect = (light_effect_t)effect; mark_app_cfg_dirty(); ESP_DIAG_EVENT("LIGHT_EVENT", "Effect changed: %d", effect); return light_driver_set_effect(g_effect); }
esp_err_t app_light_set_speed(int speed) { if (speed < 1 || speed > 10) return ESP_ERR_INVALID_ARG; g_speed = (uint8_t)speed; mark_app_cfg_dirty(); return light_driver_set_speed(g_speed); }
esp_err_t app_light_set_auto_off(int minutes) { if (minutes < 0 || minutes > 240 || (minutes % 15) != 0) return ESP_ERR_INVALID_ARG; g_auto_off_min = (uint16_t)minutes; mark_app_cfg_dirty(); ESP_DIAG_EVENT("LIGHT_EVENT", "Auto off changed: %d", minutes); arm_auto_off(); return ESP_OK; }
