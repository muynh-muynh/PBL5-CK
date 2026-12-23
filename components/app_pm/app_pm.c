#include <stdio.h>
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_sleep.h"
#include "driver/gpio.h"

#include "app_pm.h"

static const char *TAG = "app_pm";

#if CONFIG_PM_ENABLE

#define PM_MAX_CPU_FREQ_MHZ (160)
#define PM_MIN_CPU_FREQ_MHZ (40)

static bool s_pm_lock_acquired = false;
static esp_pm_lock_handle_t s_light_pm_lock = NULL;

static void on_wifi_sta_start(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    /* Enable Wi-Fi Max Modem Power Save so Baseband/MAC can sleep between DTIM beacons */
    esp_wifi_set_ps(WIFI_PS_MAX_MODEM);
}

esp_err_t app_pm_init(int wakeup_gpio)
{
    ESP_LOGI(TAG, "Initializing Power Management (DFS: %d - %d MHz, Light-sleep: %s)...",
             PM_MIN_CPU_FREQ_MHZ,
             PM_MAX_CPU_FREQ_MHZ,
#if CONFIG_FREERTOS_USE_TICKLESS_IDLE
             "ENABLED"
#else
             "DISABLED"
#endif
    );

    esp_pm_config_t pm_config = {
        .max_freq_mhz = PM_MAX_CPU_FREQ_MHZ,
        .min_freq_mhz = PM_MIN_CPU_FREQ_MHZ,
#if CONFIG_FREERTOS_USE_TICKLESS_IDLE
        .light_sleep_enable = true
#else
        .light_sleep_enable = false
#endif
    };

    esp_err_t err = esp_pm_configure(&pm_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_pm_configure failed: %s", esp_err_to_name(err));
        return err;
    }

    if (s_light_pm_lock == NULL) {
        err = esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, "light_driver", &s_light_pm_lock);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to create PM lock 'light_driver': %s", esp_err_to_name(err));
            return err;
        }
    }

    if (wakeup_gpio >= 0) {
        err = gpio_wakeup_enable((gpio_num_t)wakeup_gpio, GPIO_INTR_LOW_LEVEL);
        if (err == ESP_OK) {
            err = esp_sleep_enable_gpio_wakeup();
        }
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "GPIO %d wakeup setup warning: %s", wakeup_gpio, esp_err_to_name(err));
        }
    }

    esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_START, &on_wifi_sta_start, NULL);
    return ESP_OK;
}

esp_err_t app_pm_lock_acquire(void)
{
    if (!s_pm_lock_acquired && s_light_pm_lock != NULL) {
        esp_err_t err = esp_pm_lock_acquire(s_light_pm_lock);
        if (err == ESP_OK) {
            s_pm_lock_acquired = true;
            ESP_LOGI(TAG, "[PM LOCK] Acquired (Light ON -> Light-sleep paused)");
        } else {
            ESP_LOGE(TAG, "Failed to acquire PM lock: %s", esp_err_to_name(err));
            return err;
        }
    }
    return ESP_OK;
}

esp_err_t app_pm_lock_release(void)
{
    if (s_pm_lock_acquired && s_light_pm_lock != NULL) {
        esp_err_t err = esp_pm_lock_release(s_light_pm_lock);
        if (err == ESP_OK) {
            s_pm_lock_acquired = false;
            ESP_LOGI(TAG, "[PM LOCK] Released (Light OFF -> Light-sleep allowed)");
        } else {
            ESP_LOGE(TAG, "Failed to release PM lock: %s", esp_err_to_name(err));
            return err;
        }
    }
    return ESP_OK;
}

bool app_pm_is_locked(void)
{
    return s_pm_lock_acquired;
}

static const char *wifi_ps_to_str(wifi_ps_type_t ps)
{
    switch (ps) {
    case WIFI_PS_NONE:      return "NONE";
    case WIFI_PS_MIN_MODEM: return "MIN_MODEM";
    case WIFI_PS_MAX_MODEM: return "MAX_MODEM";
    default:                return "UNKNOWN";
    }
}

void app_pm_print_stats(void)
{
    wifi_ps_type_t ps_type = WIFI_PS_NONE;
    const char *ps_str = (esp_wifi_get_ps(&ps_type) == ESP_OK) ? wifi_ps_to_str(ps_type) : "N/A";
    ESP_LOGI(TAG, "=== PM Stats | Lock: %s | Wi-Fi PS: %s ===",
             s_pm_lock_acquired ? "LOCKED (Light ON)" : "UNLOCKED (Light-sleep allowed)",
             ps_str);
#if CONFIG_PM_PROFILING
    esp_pm_dump_locks(stdout);
#else
    ESP_LOGI(TAG, "Enable CONFIG_PM_PROFILING to dump DFS/Light-sleep percentages.");
#endif
    fflush(stdout);
}

#else

esp_err_t app_pm_init(int wakeup_gpio)
{
    (void)wakeup_gpio;
    ESP_LOGW(TAG, "CONFIG_PM_ENABLE is disabled in sdkconfig");
    return ESP_OK;
}

esp_err_t app_pm_lock_acquire(void) { return ESP_OK; }
esp_err_t app_pm_lock_release(void) { return ESP_OK; }
bool app_pm_is_locked(void) { return false; }
void app_pm_print_stats(void) { ESP_LOGI(TAG, "PM disabled (CONFIG_PM_ENABLE=n)"); }

#endif /* CONFIG_PM_ENABLE */
