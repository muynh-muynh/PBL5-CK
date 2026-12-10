#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_devices.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_schedule.h"
#include "esp_rmaker_time_sync.h"
#include "esp_rmaker_scenes.h"
#include "esp_rmaker_utils.h"
#include "app_cloud.h"

static const char *TAG = "app_cloud";
static esp_rmaker_device_t *s_light_device;
static app_cloud_callbacks_t s_callbacks;
static esp_rmaker_param_t *s_effect_param;
static esp_rmaker_param_t *s_speed_param;
static esp_rmaker_param_t *s_auto_off_param;
static const char *s_effect_values[] = {"Static", "Candle", "Halo", "Breath"};

static esp_err_t apply_single_param(const esp_rmaker_param_t *param, esp_rmaker_param_val_t val)
{
    const char *name = esp_rmaker_param_get_name(param);
    esp_err_t err = ESP_OK;
    if (strcmp(name, ESP_RMAKER_DEF_BRIGHTNESS_NAME) == 0 && s_callbacks.set_brightness) {
        err = s_callbacks.set_brightness(val.val.i);
    } else if (strcmp(name, ESP_RMAKER_DEF_HUE_NAME) == 0 && s_callbacks.set_hue) {
        err = s_callbacks.set_hue(val.val.i);
    } else if (strcmp(name, ESP_RMAKER_DEF_SATURATION_NAME) == 0 && s_callbacks.set_saturation) {
        err = s_callbacks.set_saturation(val.val.i);
    } else if (strcmp(name, "Effect") == 0 && s_callbacks.set_effect) {
        int effect = 0;
        for (int i = 0; i < 4; ++i) {
            if (val.val.s && strcmp(val.val.s, s_effect_values[i]) == 0) {
                effect = i;
                break;
            }
        }
        err = s_callbacks.set_effect(effect);
    } else if (strcmp(name, "Speed") == 0 && s_callbacks.set_speed) {
        err = s_callbacks.set_speed(val.val.i);
    } else if (strcmp(name, "AutoOffMin") == 0 && s_callbacks.set_auto_off) {
        err = s_callbacks.set_auto_off(val.val.i);
    }
    if (err == ESP_OK) {
        esp_rmaker_param_update(param, val);
    }
    return err;
}

static esp_err_t bulk_write_cb(const esp_rmaker_device_t *device, const esp_rmaker_param_write_req_t write_req[],
                               uint8_t count, void *priv_data, esp_rmaker_write_ctx_t *ctx)
{
    (void)device;
    (void)priv_data;
    if (ctx) {
        ESP_LOGI(TAG, "bulk write (%u params) from %s", count, esp_rmaker_device_cb_src_to_str(ctx->src));
    }
    const esp_rmaker_param_t *power_param = NULL;
    bool power_val = false;

    /* Pass 1: apply color, brightness, effect, speed, auto-off together before power state */
    for (uint8_t i = 0; i < count; ++i) {
        const char *name = esp_rmaker_param_get_name(write_req[i].param);
        if (strcmp(name, ESP_RMAKER_DEF_POWER_NAME) == 0) {
            power_param = write_req[i].param;
            power_val = write_req[i].val.val.b;
            continue;
        }
        apply_single_param(write_req[i].param, write_req[i].val);
    }

    /* Pass 2: apply Power last so turning ON already uses the new color/effect, and already-ON is a no-op */
    if (power_param && s_callbacks.set_power) {
        if (s_callbacks.set_power(power_val) == ESP_OK) {
            esp_rmaker_param_update(power_param, esp_rmaker_bool(power_val));
        }
    }

    esp_rmaker_report_updated_params();
    return ESP_OK;
}

esp_err_t app_cloud_init(const app_cloud_config_t *config)
{
    if (!config) return ESP_ERR_INVALID_ARG;
    s_callbacks = config->callbacks;
    esp_rmaker_config_t rm_cfg = {.enable_time_sync = false};
    esp_rmaker_node_t *node = esp_rmaker_node_init(&rm_cfg, "Smart Altar Light", "Lightbulb");
    if (!node) return ESP_FAIL;
    s_light_device = esp_rmaker_lightbulb_device_create(config->device_name ? config->device_name : "Altar Light", NULL, config->default_power);
    if (!s_light_device) return ESP_FAIL;
    esp_rmaker_device_add_bulk_cb(s_light_device, bulk_write_cb, NULL);
    esp_rmaker_device_add_param(s_light_device, esp_rmaker_brightness_param_create(ESP_RMAKER_DEF_BRIGHTNESS_NAME, config->default_brightness));
    esp_rmaker_device_add_param(s_light_device, esp_rmaker_hue_param_create(ESP_RMAKER_DEF_HUE_NAME, config->default_hue));
    esp_rmaker_device_add_param(s_light_device, esp_rmaker_saturation_param_create(ESP_RMAKER_DEF_SATURATION_NAME, config->default_saturation));

    const int effect_index = (config->default_effect >= 0 && config->default_effect < 4) ? config->default_effect : 0;
    s_effect_param = esp_rmaker_param_create("Effect", "esp.param.mode", esp_rmaker_str(s_effect_values[effect_index]), PROP_FLAG_READ | PROP_FLAG_WRITE);
    if (s_effect_param) {
        esp_rmaker_param_add_ui_type(s_effect_param, ESP_RMAKER_UI_DROPDOWN);
        esp_rmaker_param_add_valid_str_list(s_effect_param, s_effect_values, 4);
        esp_rmaker_device_add_param(s_light_device, s_effect_param);
    }
    s_speed_param = esp_rmaker_param_create("Speed", ESP_RMAKER_PARAM_SPEED, esp_rmaker_int(config->default_speed), PROP_FLAG_READ | PROP_FLAG_WRITE);
    if (s_speed_param) {
        esp_rmaker_param_add_ui_type(s_speed_param, ESP_RMAKER_UI_SLIDER);
        esp_rmaker_param_add_bounds(s_speed_param, esp_rmaker_int(1), esp_rmaker_int(10), esp_rmaker_int(1));
        esp_rmaker_device_add_param(s_light_device, s_speed_param);
    }
    s_auto_off_param = esp_rmaker_param_create("AutoOffMin", ESP_RMAKER_PARAM_INTENSITY, esp_rmaker_int(config->default_auto_off), PROP_FLAG_READ | PROP_FLAG_WRITE);
    if (s_auto_off_param) {
        esp_rmaker_param_add_ui_type(s_auto_off_param, ESP_RMAKER_UI_SLIDER);
        esp_rmaker_param_add_bounds(s_auto_off_param, esp_rmaker_int(0), esp_rmaker_int(240), esp_rmaker_int(15));
        esp_rmaker_device_add_param(s_light_device, s_auto_off_param);
    }
    esp_rmaker_node_add_device(node, s_light_device);
    esp_rmaker_scenes_enable();
    esp_rmaker_time_config_t time_cfg = {.sntp_server_name = "pool.ntp.org"};
    esp_rmaker_time_sync_init(&time_cfg);
    esp_rmaker_timezone_service_enable();
    esp_rmaker_schedule_enable();
    esp_rmaker_system_serv_config_t system_serv_config = {
        .flags = SYSTEM_SERV_FLAGS_ALL,
        .reboot_seconds = 2,
        .reset_seconds = 2,
        .reset_reboot_seconds = 2,
    };
    esp_rmaker_system_service_enable(&system_serv_config);
    ESP_LOGI(TAG, "Lightbulb + Effect/Speed/AutoOffMin initialized");
    return ESP_OK;
}

esp_err_t app_cloud_start(void) { return esp_rmaker_start(); }

esp_err_t app_cloud_report_power(bool power)
{
    if (!s_light_device) return ESP_ERR_INVALID_STATE;
    esp_rmaker_param_t *p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_POWER_NAME);
    return p ? esp_rmaker_param_update_and_report(p, esp_rmaker_bool(power)) : ESP_ERR_NOT_FOUND;
}

esp_err_t app_cloud_report_brightness(int brightness)
{
    if (!s_light_device) return ESP_ERR_INVALID_STATE;
    esp_rmaker_param_t *p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_BRIGHTNESS_NAME);
    return p ? esp_rmaker_param_update_and_report(p, esp_rmaker_int(brightness)) : ESP_ERR_NOT_FOUND;
}

esp_err_t app_cloud_report_hsv(uint16_t hue, uint8_t saturation)
{
    if (!s_light_device) return ESP_ERR_INVALID_STATE;
    esp_err_t err = ESP_OK;
    esp_rmaker_param_t *p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_HUE_NAME);
    if (p) err = esp_rmaker_param_update_and_report(p, esp_rmaker_int(hue));
    p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_SATURATION_NAME);
    if (p) {
        esp_err_t second = esp_rmaker_param_update_and_report(p, esp_rmaker_int(saturation));
        if (err == ESP_OK) err = second;
    }
    return err;
}

esp_err_t app_cloud_report_effect(int effect)
{
    if (!s_effect_param || effect < 0 || effect >= 4) return ESP_ERR_INVALID_ARG;
    return esp_rmaker_param_update_and_report(s_effect_param, esp_rmaker_str(s_effect_values[effect]));
}

esp_err_t app_cloud_report_auto_off(int minutes)
{
    if (!s_auto_off_param) return ESP_ERR_INVALID_STATE;
    return esp_rmaker_param_update_and_report(s_auto_off_param, esp_rmaker_int(minutes));
}
