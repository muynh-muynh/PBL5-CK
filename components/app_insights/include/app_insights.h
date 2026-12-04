#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Enable ESP Insights remote diagnostics sharing the RainMaker MQTT channel.
 *
 * Must be called after esp_rmaker_node_init() and before esp_rmaker_start().
 */
esp_err_t app_insights_enable(void);

#ifdef __cplusplus
}
#endif
