#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Optional hardware health-check callback executed during Phase 1 OTA diagnostics.
 * @return true if hardware/driver is healthy, false to trigger OTA rollback.
 */
typedef bool (*app_ota_hw_check_cb_t)(void);

/**
 * @brief Enable RainMaker OTA service with 2-phase rollback diagnostics.
 *
 * @param hw_check_cb Optional callback to verify peripheral driver health on first boot after OTA.
 * @return ESP_OK on success.
 */
esp_err_t app_ota_enable(app_ota_hw_check_cb_t hw_check_cb);

#ifdef __cplusplus
}
#endif
