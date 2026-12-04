#include <stdio.h>
#include <string.h>
#include "esp_log.h"

#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_standard_devices.h"
#include "esp_rmaker_schedule.h"
#include "esp_rmaker_time_sync.h"
#include "esp_rmaker_utils.h"

#include "app_cloud.h"

static const char *TAG = "app_cloud";

static esp_rmaker_device_t *s_light_device = NULL;
static app_cloud_callbacks_t s_callbacks = {0};

static esp_err_t write_cb(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
                          const esp_rmaker_param_val_t val, void *priv_data, esp_rmaker_write_ctx_t *ctx)
{
    (void)priv_data;
    if (ctx) {
        ESP_LOGI(TAG, "==> [Control Command via %s]: param '%s'",
                 esp_rmaker_device_cb_src_to_str(ctx->src),
                 esp_rmaker_param_get_name(param));
    }

    const char *device_name = esp_rmaker_device_get_name(device);
    const char *param_name = esp_rmaker_param_get_name(param);

    if (strcmp(param_name, ESP_RMAKER_DEF_POWER_NAME) == 0) {
        ESP_LOGI(TAG, "Setting Power: %s for %s", val.val.b ? "ON" : "OFF", device_name);
        if (s_callbacks.set_power) {
            s_callbacks.set_power(val.val.b);
        }
    } else if (strcmp(param_name, ESP_RMAKER_DEF_BRIGHTNESS_NAME) == 0) {
        ESP_LOGI(TAG, "Setting Brightness: %d for %s", val.val.i, device_name);
        if (s_callbacks.set_brightness) {
            s_callbacks.set_brightness(val.val.i);
        }
    } else if (strcmp(param_name, ESP_RMAKER_DEF_HUE_NAME) == 0) {
        ESP_LOGI(TAG, "Setting Hue: %d for %s", val.val.i, device_name);
        if (s_callbacks.set_hue) {
            s_callbacks.set_hue(val.val.i);
        }
    } else if (strcmp(param_name, ESP_RMAKER_DEF_SATURATION_NAME) == 0) {
        ESP_LOGI(TAG, "Setting Saturation: %d for %s", val.val.i, device_name);
        if (s_callbacks.set_saturation) {
            s_callbacks.set_saturation(val.val.i);
        }
    } else {
        return ESP_OK;
    }

    esp_rmaker_param_update_and_report(param, val);
    return ESP_OK;
}

esp_err_t app_cloud_init(const app_cloud_config_t *config)
{
    if (!config) {
        return ESP_ERR_INVALID_ARG;
    }
    s_callbacks = config->callbacks;

    esp_rmaker_config_t rainmaker_cfg = {
        .enable_time_sync = false,
    };
    esp_rmaker_node_t *node = esp_rmaker_node_init(&rainmaker_cfg, "Smart Altar Light", "Lightbulb");
    if (!node) {
        ESP_LOGE(TAG, "Could not initialize RainMaker node");
        return ESP_FAIL;
    }

    const char *dev_name = config->device_name ? config->device_name : "Altar Light";
    s_light_device = esp_rmaker_lightbulb_device_create(dev_name, NULL, config->default_power);
    if (!s_light_device) {
        ESP_LOGE(TAG, "Could not create Lightbulb device");
        return ESP_FAIL;
    }

    esp_rmaker_device_add_cb(s_light_device, write_cb, NULL);
    esp_rmaker_device_add_param(s_light_device,
                                esp_rmaker_brightness_param_create(ESP_RMAKER_DEF_BRIGHTNESS_NAME, config->default_brightness));
    esp_rmaker_device_add_param(s_light_device,
                                esp_rmaker_hue_param_create(ESP_RMAKER_DEF_HUE_NAME, config->default_hue));
    esp_rmaker_device_add_param(s_light_device,
                                esp_rmaker_saturation_param_create(ESP_RMAKER_DEF_SATURATION_NAME, config->default_saturation));
    esp_rmaker_node_add_device(node, s_light_device);

    /* Enable SNTP Time Sync, Timezone, Offline Scheduling & System Service */
    esp_rmaker_time_config_t time_config = {
        .sntp_server_name = "pool.ntp.org",
    };
    esp_rmaker_time_sync_init(&time_config);
    esp_rmaker_timezone_service_enable();
    esp_rmaker_schedule_enable();
    esp_rmaker_system_service_enable(NULL);

    ESP_LOGI(TAG, "RainMaker Cloud + Local Control + Schedules + Voice-ready Lightbulb initialized");
    return ESP_OK;
}

esp_err_t app_cloud_start(void)
{
    return esp_rmaker_start();
}

esp_err_t app_cloud_report_power(bool power)
{
    if (!s_light_device) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_rmaker_param_t *p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_POWER_NAME);
    if (p) {
        return esp_rmaker_param_update_and_report(p, esp_rmaker_bool(power));
    }
    return ESP_ERR_NOT_FOUND;
}

esp_err_t app_cloud_report_hsv(uint16_t hue, uint8_t saturation)
{
    if (!s_light_device) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = ESP_OK;
    esp_rmaker_param_t *hue_p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_HUE_NAME);
    if (hue_p) {
        err = esp_rmaker_param_update_and_report(hue_p, esp_rmaker_int(hue));
    }
    esp_rmaker_param_t *sat_p = esp_rmaker_device_get_param_by_name(s_light_device, ESP_RMAKER_DEF_SATURATION_NAME);
    if (sat_p) {
        esp_err_t err2 = esp_rmaker_param_update_and_report(sat_p, esp_rmaker_int(saturation));
        if (err == ESP_OK) err = err2;
    }
    return err;
}
