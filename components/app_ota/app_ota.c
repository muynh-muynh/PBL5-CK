#include <stdio.h>
#include "esp_log.h"
#include "esp_event.h"
#include "esp_rmaker_ota.h"
#include "app_storage.h"
#include "app_ota.h"

static const char *TAG = "app_ota";

extern const char ota_server_cert[] asm("_binary_server_crt_start");
static app_ota_hw_check_cb_t s_hw_check_cb = NULL;

static esp_rmaker_ota_diag_status_t app_ota_diagnostic(esp_rmaker_ota_diag_priv_t *ota_diag_priv, void *priv)
{
    (void)priv;
    ESP_LOGI(TAG, "[OTA Diagnostic] Post-OTA Health Check (State: %d)",
             ota_diag_priv ? ota_diag_priv->state : -1);

    if (ota_diag_priv && ota_diag_priv->state == OTA_DIAG_STATE_INIT) {
        if (s_hw_check_cb && !s_hw_check_cb()) {
            ESP_LOGE(TAG, "OTA Diagnostics FAILED: Hardware driver check failed!");
            return OTA_DIAG_STATUS_FAIL;
        }

        if (app_storage_init() != ESP_OK) {
            ESP_LOGE(TAG, "OTA Diagnostics FAILED: NVS storage integrity error!");
            return OTA_DIAG_STATUS_FAIL;
        }

        ESP_LOGI(TAG, "Phase 1 Diagnostics PASSED. Waiting for Cloud MQTT connection...");
        return OTA_DIAG_STATUS_SUCCESS;
    } else if (ota_diag_priv && ota_diag_priv->state == OTA_DIAG_STATE_POST_MQTT) {
        ESP_LOGI(TAG, "Phase 2: MQTT Connected! OTA verified valid, rollback cancelled.");
        return OTA_DIAG_STATUS_SUCCESS;
    }

    return OTA_DIAG_STATUS_SUCCESS;
}

esp_err_t app_ota_enable(app_ota_hw_check_cb_t hw_check_cb)
{
    s_hw_check_cb = hw_check_cb;
    esp_rmaker_ota_config_t ota_config = {
        .server_cert = ota_server_cert,
        .ota_diag = app_ota_diagnostic,
    };
    esp_err_t err = esp_rmaker_ota_enable(&ota_config, OTA_USING_PARAMS);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "RainMaker OTA Service enabled (2-Phase Rollback Diagnostics)");
    } else {
        ESP_LOGE(TAG, "Failed to enable OTA Service: %s", esp_err_to_name(err));
    }
    return err;
}
