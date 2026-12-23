#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "iot_led.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LIGHT_FX_STATIC = 0,
    LIGHT_FX_CANDLE,
    LIGHT_FX_HALO,
    LIGHT_FX_BREATH,
    LIGHT_FX_RAINBOW,
    LIGHT_FX_WAVE,      /* Sóng nhịp điệu trôi quanh vòng LED (Waves) */
    LIGHT_FX_BLOOM,     /* Bung nở hoa sen: nhịp lóe nở rồi tan (Bloom) */
    LIGHT_FX_INCENSE,   /* Nếp khói trầm: hồng ánh trầm bay chậm (Incense) */
    LIGHT_FX_AURORA,    /* Quang phổ Bắc Cực: dải lạnh chảy mềm (Aurora) */
    LIGHT_FX_VIGIL,     /* Ánh thánh đường: nhịp suy niệm chậm kiểu tụ huyền (Vigil) */
    LIGHT_FX_FIRE_FLICKER, /* Lửa đom đóm: cháy bập bùng ngẫu nhiên (Fire) */
    LIGHT_FX_COMET,     /* Sao chổi: đuôi sáng lướt quanh vòng (Comet) */
    LIGHT_FX_TWINKLE,   /* Sao đêm: các hạt lấp lánh ngẫu nhiên (Twinkle) */
} light_effect_t;

#define LIGHT_FX_COUNT (LIGHT_FX_TWINKLE + 1)

enum light_mode {
    MODE_NONE = 0,
    MODE_RGB = 1,
    MODE_HSV = 2,
    MODE_CTB = 3,
    MODE_ON = 4,
    MODE_OFF = 5,
    MODE_HUE_INCREASE = 4,
    MODE_HUE_DECREASE = 5,
    MODE_WARM_INCREASE = 6,
    MODE_WARM_DECREASE = 7,
    MODE_BRIGHTNESS_INCREASE = 8,
    MODE_BRIGHTNESS_DECREASE = 9,
};

typedef struct {
    gpio_num_t gpio_ws2812;
    gpio_num_t gpio_ws2812_mirror; /* Optional 2nd synced data GPIO (>0 and != gpio_ws2812; 0 or GPIO_NUM_NC = disabled) */
    uint16_t num_leds;
    gpio_num_t gpio_red;
    gpio_num_t gpio_green;
    gpio_num_t gpio_blue;
    gpio_num_t gpio_cold;
    gpio_num_t gpio_warm;
    uint32_t fade_period_ms;
    uint32_t blink_period_ms;
    uint32_t freq_hz;
    ledc_clk_cfg_t clk_cfg;
    ledc_timer_bit_t duty_resolution;
    uint8_t max_brightness_pct;
    uint8_t ring_start_offset;
    bool ring_reverse;
} light_driver_config_t;

esp_err_t light_driver_init(light_driver_config_t *config);
esp_err_t light_driver_deinit(void);
esp_err_t light_driver_config(uint32_t fade_period_ms, uint32_t blink_period_ms);

esp_err_t light_driver_set_hue(uint16_t hue);
esp_err_t light_driver_set_saturation(uint8_t saturation);
esp_err_t light_driver_set_value(uint8_t value);
esp_err_t light_driver_set_color_temperature(uint8_t color_temperature);
esp_err_t light_driver_set_brightness(uint8_t brightness);
esp_err_t light_driver_set_hsv(uint16_t hue, uint8_t saturation, uint8_t value);
esp_err_t light_driver_set_ctb(uint8_t color_temperature, uint8_t brightness);
esp_err_t light_driver_set_switch(bool status);
esp_err_t light_driver_set_rgb(uint8_t red, uint8_t green, uint8_t blue);

uint16_t light_driver_get_hue(void);
uint8_t light_driver_get_saturation(void);
uint8_t light_driver_get_value(void);
esp_err_t light_driver_get_hsv(uint16_t *hue, uint8_t *saturation, uint8_t *value);
uint8_t light_driver_get_color_temperature(void);
uint8_t light_driver_get_brightness(void);
esp_err_t light_driver_get_ctb(uint8_t *color_temperature, uint8_t *brightness);
bool light_driver_get_switch(void);
uint8_t light_driver_get_mode(void);

esp_err_t light_driver_set_effect(light_effect_t fx);
light_effect_t light_driver_get_effect(void);
esp_err_t light_driver_set_speed(uint8_t speed);
uint8_t light_driver_get_speed(void);
bool light_driver_is_ready(void);

esp_err_t light_driver_status_effect_start(uint8_t red, uint8_t green, uint8_t blue);
esp_err_t light_driver_status_effect_stop(void);
esp_err_t light_driver_provisioning_start(void);
esp_err_t light_driver_provisioning_stop(void);

esp_err_t light_driver_breath_start(uint8_t red, uint8_t green, uint8_t blue);
esp_err_t light_driver_breath_stop(void);
esp_err_t light_driver_blink_start(uint8_t red, uint8_t green, uint8_t blue);
esp_err_t light_driver_blink_stop(void);
esp_err_t light_driver_fade_brightness(uint8_t brightness);
esp_err_t light_driver_fade_hue(uint16_t hue);
esp_err_t light_driver_fade_warm(uint8_t color_temperature);
esp_err_t light_driver_fade_stop(void);

#ifdef __cplusplus
}
#endif
