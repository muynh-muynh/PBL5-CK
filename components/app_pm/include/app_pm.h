#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Power Management (DFS 40-160 MHz, Tickless Idle Light-sleep,
 *        PM lock, GPIO wakeup, and Wi-Fi Max Modem Power Save).
 *
 * @param wakeup_gpio GPIO number used to wake the chip from Light-sleep (e.g. Boot button).
 *                    Pass -1 to skip GPIO wakeup configuration.
 * @return ESP_OK on success or appropriate error code.
 */
esp_err_t app_pm_init(int wakeup_gpio);

/**
 * @brief Acquire PM lock to prevent Light-sleep while LED output is active.
 */
esp_err_t app_pm_lock_acquire(void);

/**
 * @brief Release PM lock to permit automatic Light-sleep when LED is OFF.
 */
esp_err_t app_pm_lock_release(void);

/**
 * @brief Query whether the light PM lock is currently held.
 */
bool app_pm_is_locked(void);

/**
 * @brief Print Power Management stats (PM lock, Wi-Fi PS, DFS/Light-sleep profiling) to stdout.
 */
void app_pm_print_stats(void);

#ifdef __cplusplus
}
#endif
