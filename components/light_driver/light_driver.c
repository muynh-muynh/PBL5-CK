#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "light_driver.h"
#include "ws2812_driver.h"
#include "app_storage.h"

#define LIGHT_STORE_KEY "light_status"
#define LIGHT_STORE_VERSION 2U
#define LIGHT_MAX_PIXELS 256U
#define LIGHT_FX_PERIOD_MS 33U
#define LIGHT_SAVE_DEBOUNCE_US 2000000ULL
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef struct {
    uint16_t version;
    uint16_t size;
    uint8_t on;
    uint16_t hue;
    uint8_t saturation;
    uint8_t brightness;
    uint8_t effect;
    uint8_t speed;
} light_store_t;

typedef struct {
    bool on;
    uint16_t hue;
    uint8_t saturation;
    uint8_t brightness;
    light_effect_t effect;
    uint8_t speed;
    uint8_t max_brightness_pct;
} light_state_t;

static light_state_t s_state;
static bool s_ready;
static uint16_t s_led_count;
static uint8_t s_ring_offset;
static bool s_ring_reverse;
static const uint8_t s_gamma_anchor[] = {
    0, 1, 3, 6, 12, 20, 30, 43, 56, 73, 91, 114, 138, 164, 191, 223, 255
};
static uint8_t s_gamma[256];
static uint8_t s_candle_current[LIGHT_MAX_PIXELS];
static uint8_t s_candle_target[LIGHT_MAX_PIXELS];
static uint32_t s_candle_next_ms[LIGHT_MAX_PIXELS];
static uint32_t s_random = 0x8A5F1234U;
static uint32_t s_phase_ms;
static uint32_t s_wind_start_ms;
static uint32_t s_wind_end_ms;
static uint32_t s_next_wind_ms = 7000U;
static SemaphoreHandle_t s_frame_mutex;
static TaskHandle_t s_fx_task;
static esp_timer_handle_t s_save_timer;
static bool s_state_dirty;
static bool s_status_active;
static uint8_t s_status_kind;
static uint8_t s_status_r;
static uint8_t s_status_g;
static uint8_t s_status_b;
static bool s_fade_active;
static bool s_fade_target_on;
static uint32_t s_fade_ms;
static int64_t s_fade_start_us;

static uint32_t random_next(void)
{
    s_random = s_random * 1664525U + 1013904223U;
    return s_random;
}

static uint8_t gamma_apply(uint8_t value)
{
    return s_gamma[value];
}

static void hsv_to_rgb(uint16_t hue, uint8_t saturation, uint8_t value,
                       uint8_t *red, uint8_t *green, uint8_t *blue)
{
    uint16_t h = hue % 360U;
    uint16_t region = h / 60U;
    uint16_t remainder = (uint16_t)(((h % 60U) * 255U) / 60U);
    uint32_t p = (uint32_t)value * (100U - saturation) / 100U;
    uint32_t q_drop = (uint32_t)saturation * remainder * 100U / 255U;
    uint32_t t_drop = (uint32_t)saturation * (255U - remainder) * 100U / 255U;
    uint32_t q = (uint32_t)value * (10000U - q_drop) / 10000U;
    uint32_t t = (uint32_t)value * (10000U - t_drop) / 10000U;
    uint8_t r = 0, g = 0, b = 0;

    switch (region) {
    case 0: r = value; g = (uint8_t)t; b = (uint8_t)p; break;
    case 1: r = (uint8_t)q; g = value; b = (uint8_t)p; break;
    case 2: r = (uint8_t)p; g = value; b = (uint8_t)t; break;
    case 3: r = (uint8_t)p; g = (uint8_t)q; b = value; break;
    case 4: r = (uint8_t)t; g = (uint8_t)p; b = value; break;
    default: r = value; g = (uint8_t)p; b = (uint8_t)q; break;
    }
    *red = (uint8_t)((uint16_t)r * 255U / 100U);
    *green = (uint8_t)((uint16_t)g * 255U / 100U);
    *blue = (uint8_t)((uint16_t)b * 255U / 100U);
}

static void rgb_to_hsv(uint8_t red, uint8_t green, uint8_t blue,
                       uint16_t *hue, uint8_t *saturation, uint8_t *value)
{
    uint8_t max_value = red;
    uint8_t min_value = red;
    if (green > max_value) max_value = green;
    if (blue > max_value) max_value = blue;
    if (green < min_value) min_value = green;
    if (blue < min_value) min_value = blue;
    uint8_t delta = (uint8_t)(max_value - min_value);

    *value = (uint8_t)(((uint16_t)max_value * 100U + 127U) / 255U);
    if (max_value == 0 || delta == 0) {
        *hue = 0;
        *saturation = 0;
        return;
    }
    *saturation = (uint8_t)(((uint16_t)delta * 100U + max_value / 2U) / max_value);
    int32_t h;
    if (max_value == red) {
        h = 60 * ((int32_t)green - (int32_t)blue) / delta;
    } else if (max_value == green) {
        h = 60 * (2 + ((int32_t)blue - (int32_t)red) / delta);
    } else {
        h = 60 * (4 + ((int32_t)red - (int32_t)green) / delta);
    }
    if (h < 0) h += 360;
    *hue = (uint16_t)h % 360U;
}

static void ctb_to_rgb(uint8_t color_temperature, uint8_t brightness,
                       uint8_t *red, uint8_t *green, uint8_t *blue)
{
    uint16_t warm = (uint16_t)(100U - color_temperature);
    uint16_t cool = color_temperature;
    uint16_t raw_r = (255U * warm + 200U * cool) / 100U;
    uint16_t raw_g = (180U * warm + 225U * cool) / 100U;
    uint16_t raw_b = (100U * warm + 255U * cool) / 100U;
    *red = (uint8_t)((raw_r * brightness) / 100U);
    *green = (uint8_t)((raw_g * brightness) / 100U);
    *blue = (uint8_t)((raw_b * brightness) / 100U);
}

static uint8_t fade_percent(void)
{
    if (!s_fade_active || s_fade_ms == 0) return s_state.on ? 100U : 0U;
    uint64_t elapsed = (uint64_t)(esp_timer_get_time() - s_fade_start_us) / 1000ULL;
    if (elapsed >= s_fade_ms) return s_fade_target_on ? 100U : 0U;
    uint32_t progress = (uint32_t)(elapsed * 100U / s_fade_ms);
    return s_fade_target_on ? (uint8_t)progress : (uint8_t)(100U - progress);
}

static uint16_t physical_index(uint16_t logical_index)
{
    uint16_t physical = s_ring_reverse ? (uint16_t)(s_led_count - 1U - logical_index) : logical_index;
    return (uint16_t)((physical + s_ring_offset) % s_led_count);
}

static void write_scaled(uint16_t logical_index, uint8_t red, uint8_t green, uint8_t blue,
                         uint8_t brightness_pct, uint8_t effect_pct)
{
    uint32_t fade = fade_percent();
    uint32_t level = (uint32_t)s_state.max_brightness_pct * brightness_pct * effect_pct * fade;
    uint8_t out_r = (uint8_t)((uint32_t)red * level / 1000000U);
    uint8_t out_g = (uint8_t)((uint32_t)green * level / 1000000U);
    uint8_t out_b = (uint8_t)((uint32_t)blue * level / 1000000U);
    ws2812_set_pixel(physical_index(logical_index), gamma_apply(out_r), gamma_apply(out_g), gamma_apply(out_b));
}

static void fill_static(uint8_t red, uint8_t green, uint8_t blue, uint8_t brightness_pct)
{
    for (uint16_t i = 0; i < s_led_count; ++i) {
        write_scaled(i, red, green, blue, brightness_pct, 100U);
    }
}

static uint8_t breathing_factor(void)
{
    static const uint8_t lut[] = {5, 10, 18, 29, 42, 57, 71, 84, 94, 100, 100, 94, 84, 71, 57, 42, 29, 18, 10};
    uint32_t position = (s_phase_ms % 4500U) * (uint32_t)ARRAY_SIZE(lut) / 4500U;
    return lut[position < ARRAY_SIZE(lut) ? position : ARRAY_SIZE(lut) - 1U];
}

static int16_t halo_hue_drift(void)
{
    uint32_t position = s_phase_ms % 60000U;
    if (position < 30000U) return (int16_t)(-15 + (int32_t)position * 30 / 30000);
    return (int16_t)(15 - (int32_t)(position - 30000U) * 30 / 30000);
}

static void render_frame(void)
{
    if (!s_state.on && !s_status_active && !s_fade_active) {
        ws2812_clear();
        ws2812_refresh();
        return;
    }

    if (s_status_active) {
        uint8_t factor = 100U;
        if (s_status_kind == 1U) factor = ((s_phase_ms / 250U) & 1U) ? 0U : 100U;
        if (s_status_kind == 2U) factor = breathing_factor();
        for (uint16_t i = 0; i < s_led_count; ++i) {
            write_scaled(i, s_status_r, s_status_g, s_status_b, 100U, factor);
        }
        ws2812_refresh();
        return;
    }

    uint8_t base_r, base_g, base_b;
    hsv_to_rgb(s_state.hue, s_state.saturation, 100U, &base_r, &base_g, &base_b);
    switch (s_state.effect) {
    case LIGHT_FX_STATIC:
        fill_static(base_r, base_g, base_b, s_state.brightness);
        break;
    case LIGHT_FX_BREATH: {
        uint8_t factor = breathing_factor();
        for (uint16_t i = 0; i < s_led_count; ++i) write_scaled(i, base_r, base_g, base_b, s_state.brightness, factor);
        break;
    }
    case LIGHT_FX_HALO: {
        uint32_t period = 12000U - (uint32_t)(s_state.speed - 1U) * 400U;
        uint16_t head = (uint16_t)((s_phase_ms * s_led_count / period) % s_led_count);
        int16_t drift = halo_hue_drift();
        uint16_t hue = (uint16_t)((360 + (int)s_state.hue + drift) % 360);
        hsv_to_rgb(hue, s_state.saturation, 100U, &base_r, &base_g, &base_b);
        for (uint16_t i = 0; i < s_led_count; ++i) {
            uint16_t distance = (i > head) ? (uint16_t)(i - head) : (uint16_t)(head - i);
            if (distance > s_led_count / 2U) distance = (uint16_t)(s_led_count - distance);
            uint8_t factor = distance >= 3U ? 35U : (uint8_t)(35U + (65U * (3U - distance) * (3U - distance)) / 9U);
            write_scaled(i, base_r, base_g, base_b, s_state.brightness, factor);
        }
        break;
    }
    case LIGHT_FX_CANDLE:
    default: {
        bool wind = s_phase_ms >= s_wind_start_ms && s_phase_ms < s_wind_end_ms;
        if (s_phase_ms >= s_next_wind_ms) {
            s_wind_start_ms = s_phase_ms;
            s_wind_end_ms = s_phase_ms + 200U;
            s_next_wind_ms = s_phase_ms + 5000U + random_next() % 10001U;
            wind = true;
        }
        for (uint16_t i = 0; i < s_led_count; ++i) {
            if (s_phase_ms >= s_candle_next_ms[i]) {
                s_candle_target[i] = (uint8_t)(55U + random_next() % 46U);
                s_candle_next_ms[i] = s_phase_ms + 80U + random_next() % 171U;
            }
            s_candle_current[i] = (uint8_t)((3U * s_candle_current[i] + s_candle_target[i]) / 4U);
            uint8_t candle_brightness = s_candle_current[i];
            uint16_t candle_hue = s_state.hue;
            uint8_t candle_r = base_r;
            uint8_t candle_g = base_g;
            uint8_t candle_b = base_b;
            if (wind) {
                candle_brightness = (uint8_t)((uint16_t)candle_brightness * 70U / 100U);
                candle_hue = (uint16_t)((candle_hue + 354U) % 360U);
                hsv_to_rgb(candle_hue, s_state.saturation, 100U, &candle_r, &candle_g, &candle_b);
            }
            write_scaled(i, candle_r, candle_g, candle_b,
                         (uint8_t)((uint16_t)s_state.brightness * candle_brightness / 100U), 100U);
        }
        break;
    }
    }
    ws2812_refresh();
}

static void save_state_cb(void *arg)
{
    (void)arg;
    light_store_t stored = {
        .version = LIGHT_STORE_VERSION,
        .size = sizeof(light_store_t),
        .on = s_state.on ? 1U : 0U,
        .hue = s_state.hue,
        .saturation = s_state.saturation,
        .brightness = s_state.brightness,
        .effect = (uint8_t)s_state.effect,
        .speed = s_state.speed,
    };
    if (s_state_dirty && app_storage_set(LIGHT_STORE_KEY, &stored, sizeof(stored)) == ESP_OK) s_state_dirty = false;
}

static void mark_state_dirty(void)
{
    s_state_dirty = true;
    if (s_save_timer) {
        esp_timer_stop(s_save_timer);
        esp_timer_start_once(s_save_timer, LIGHT_SAVE_DEBOUNCE_US);
    }
}

static void wake_fx_task(void)
{
    if (s_fx_task) xTaskNotifyGive(s_fx_task);
}

static esp_err_t refresh(bool persist)
{
    if (s_frame_mutex) xSemaphoreTake(s_frame_mutex, portMAX_DELAY);
    render_frame();
    if (persist) mark_state_dirty();
    if (s_frame_mutex) xSemaphoreGive(s_frame_mutex);
    wake_fx_task();
    return ESP_OK;
}

static void light_fx_task(void *arg)
{
    (void)arg;
    for (;;) {
        if (s_frame_mutex) xSemaphoreTake(s_frame_mutex, portMAX_DELAY);
        bool active = s_status_active || s_fade_active || (s_state.on && s_state.effect != LIGHT_FX_STATIC);
        if (active) {
            render_frame();
            s_phase_ms += LIGHT_FX_PERIOD_MS;
            if (s_fade_active && (uint64_t)(esp_timer_get_time() - s_fade_start_us) / 1000ULL >= s_fade_ms) s_fade_active = false;
        }
        if (s_frame_mutex) xSemaphoreGive(s_frame_mutex);
        if (active) vTaskDelay(pdMS_TO_TICKS(LIGHT_FX_PERIOD_MS));
        else ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}

esp_err_t light_driver_init(light_driver_config_t *config)
{
    if (!config || config->num_leds == 0 || config->num_leds > LIGHT_MAX_PIXELS) return ESP_ERR_INVALID_ARG;
    if (config->max_brightness_pct > 100U) return ESP_ERR_INVALID_ARG;
    s_led_count = config->num_leds;
    s_ring_offset = config->ring_start_offset;
    s_ring_reverse = config->ring_reverse;
    s_state.max_brightness_pct = config->max_brightness_pct ? config->max_brightness_pct : 60U;
    s_frame_mutex = xSemaphoreCreateMutex();
    if (!s_frame_mutex) return ESP_ERR_NO_MEM;

    for (uint16_t i = 0; i < ARRAY_SIZE(s_gamma_anchor); ++i) {
        uint16_t start = (uint16_t)(i * 255U / (ARRAY_SIZE(s_gamma_anchor) - 1U));
        uint16_t end = (i + 1U < ARRAY_SIZE(s_gamma_anchor)) ?
                       (uint16_t)((i + 1U) * 255U / (ARRAY_SIZE(s_gamma_anchor) - 1U)) : 255U;
        for (uint16_t value = start; value <= end && value < ARRAY_SIZE(s_gamma); ++value) {
            uint16_t span = end > start ? (uint16_t)(end - start) : 1U;
            s_gamma[value] = (uint8_t)(s_gamma_anchor[i] +
                ((uint16_t)(s_gamma_anchor[i + (i + 1U < ARRAY_SIZE(s_gamma_anchor) ? 1U : 0U)] - s_gamma_anchor[i]) * (value - start)) / span);
        }
    }
    light_store_t stored = {0};
    esp_err_t err = app_storage_get(LIGHT_STORE_KEY, &stored, sizeof(stored));
    if (err == ESP_OK && stored.version == LIGHT_STORE_VERSION && stored.size == sizeof(light_store_t) &&
        stored.hue <= 360U && stored.saturation <= 100U && stored.brightness <= 100U &&
        stored.effect <= LIGHT_FX_BREATH && stored.speed >= 1U && stored.speed <= 10U) {
        s_state.on = stored.on != 0;
        s_state.hue = stored.hue;
        s_state.saturation = stored.saturation;
        s_state.brightness = stored.brightness;
        s_state.effect = (light_effect_t)stored.effect;
        s_state.speed = stored.speed;
    } else {
        s_state.on = true;
        s_state.hue = 35U;
        s_state.saturation = 85U;
        s_state.brightness = 40U;
        s_state.effect = LIGHT_FX_STATIC;
        s_state.speed = 5U;
    }

    err = ws2812_init(config->gpio_ws2812, s_led_count);
    if (err != ESP_OK) return err;
    s_ready = true;
    for (uint16_t i = 0; i < s_led_count; ++i) {
        s_candle_current[i] = 100U;
        s_candle_target[i] = 100U;
        s_candle_next_ms[i] = 0U;
    }
    esp_timer_create_args_t save_args = {.callback = save_state_cb, .name = "light_save"};
    err = esp_timer_create(&save_args, &s_save_timer);
    if (err != ESP_OK) return err;
    if (xTaskCreate(light_fx_task, "light_fx", 768, NULL, 2, &s_fx_task) != pdPASS) return ESP_ERR_NO_MEM;
    return refresh(false);
}

esp_err_t light_driver_deinit(void)
{
    s_ready = false;
    return ESP_OK;
}

esp_err_t light_driver_config(uint32_t fade_period_ms, uint32_t blink_period_ms)
{
    (void)fade_period_ms;
    (void)blink_period_ms;
    return ESP_OK;
}

esp_err_t light_driver_set_switch(bool status)
{
    s_state.on = status;
    s_fade_target_on = status;
    s_fade_ms = status ? 600U : 800U;
    s_fade_start_us = esp_timer_get_time();
    s_fade_active = true;
    return refresh(true);
}

bool light_driver_get_switch(void) { return s_state.on; }

esp_err_t light_driver_set_hsv(uint16_t hue, uint8_t saturation, uint8_t value)
{
    if (hue > 360U || saturation > 100U || value > 100U) return ESP_ERR_INVALID_ARG;
    s_state.hue = hue;
    s_state.saturation = saturation;
    s_state.brightness = value;
    s_state.on = true;
    return refresh(true);
}

esp_err_t light_driver_set_rgb(uint8_t red, uint8_t green, uint8_t blue)
{
    rgb_to_hsv(red, green, blue, &s_state.hue, &s_state.saturation, &s_state.brightness);
    s_state.on = true;
    s_state.effect = LIGHT_FX_STATIC;
    return refresh(true);
}

esp_err_t light_driver_set_ctb(uint8_t color_temperature, uint8_t brightness)
{
    if (color_temperature > 100U || brightness > 100U) return ESP_ERR_INVALID_ARG;
    uint8_t red, green, blue;
    ctb_to_rgb(color_temperature, brightness, &red, &green, &blue);
    return light_driver_set_rgb(red, green, blue);
}

esp_err_t light_driver_set_hue(uint16_t hue) { return light_driver_set_hsv(hue, s_state.saturation, s_state.brightness); }
esp_err_t light_driver_set_saturation(uint8_t saturation) { return light_driver_set_hsv(s_state.hue, saturation, s_state.brightness); }
esp_err_t light_driver_set_value(uint8_t value) { return light_driver_set_brightness(value); }
esp_err_t light_driver_set_color_temperature(uint8_t color_temperature) { return light_driver_set_ctb(color_temperature, s_state.brightness); }

esp_err_t light_driver_set_brightness(uint8_t brightness)
{
    if (brightness > 100U) return ESP_ERR_INVALID_ARG;
    s_state.brightness = brightness;
    return refresh(true);
}

uint16_t light_driver_get_hue(void) { return s_state.hue; }
uint8_t light_driver_get_saturation(void) { return s_state.saturation; }
uint8_t light_driver_get_value(void) { return s_state.brightness; }
uint8_t light_driver_get_brightness(void) { return s_state.brightness; }
uint8_t light_driver_get_color_temperature(void) { return 50U; }
uint8_t light_driver_get_mode(void) { return MODE_HSV; }

esp_err_t light_driver_get_hsv(uint16_t *hue, uint8_t *saturation, uint8_t *value)
{
    if (hue) *hue = s_state.hue;
    if (saturation) *saturation = s_state.saturation;
    if (value) *value = s_state.brightness;
    return ESP_OK;
}

esp_err_t light_driver_get_ctb(uint8_t *color_temperature, uint8_t *brightness)
{
    if (color_temperature) *color_temperature = 50U;
    if (brightness) *brightness = s_state.brightness;
    return ESP_OK;
}

esp_err_t light_driver_set_effect(light_effect_t effect)
{
    if (effect > LIGHT_FX_BREATH) return ESP_ERR_INVALID_ARG;
    s_state.effect = effect;
    return refresh(true);
}

light_effect_t light_driver_get_effect(void) { return s_state.effect; }

esp_err_t light_driver_set_speed(uint8_t speed)
{
    if (speed < 1U || speed > 10U) return ESP_ERR_INVALID_ARG;
    s_state.speed = speed;
    return refresh(true);
}

uint8_t light_driver_get_speed(void) { return s_state.speed; }
bool light_driver_is_ready(void) { return s_ready; }

static esp_err_t start_status(uint8_t kind, uint8_t red, uint8_t green, uint8_t blue)
{
    s_status_active = true;
    s_status_kind = kind;
    s_status_r = red;
    s_status_g = green;
    s_status_b = blue;
    return refresh(false);
}

esp_err_t light_driver_status_effect_start(uint8_t red, uint8_t green, uint8_t blue) { return start_status(1U, red, green, blue); }
esp_err_t light_driver_status_effect_stop(void) { s_status_active = false; return refresh(false); }
esp_err_t light_driver_provisioning_start(void) { return start_status(2U, 0U, 0U, 255U); }
esp_err_t light_driver_provisioning_stop(void) { return light_driver_status_effect_stop(); }
esp_err_t light_driver_breath_start(uint8_t red, uint8_t green, uint8_t blue) { (void)red; (void)green; (void)blue; return light_driver_set_effect(LIGHT_FX_BREATH); }
esp_err_t light_driver_breath_stop(void) { return light_driver_set_effect(LIGHT_FX_STATIC); }
esp_err_t light_driver_blink_start(uint8_t red, uint8_t green, uint8_t blue) { return start_status(1U, red, green, blue); }
esp_err_t light_driver_blink_stop(void) { return light_driver_status_effect_stop(); }
esp_err_t light_driver_fade_brightness(uint8_t brightness) { return light_driver_set_brightness(brightness); }
esp_err_t light_driver_fade_hue(uint16_t hue) { return light_driver_set_hue(hue); }
esp_err_t light_driver_fade_warm(uint8_t color_temperature) { return light_driver_set_color_temperature(color_temperature); }
esp_err_t light_driver_fade_stop(void) { s_fade_active = false; return refresh(false); }
