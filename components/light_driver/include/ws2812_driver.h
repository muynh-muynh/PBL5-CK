#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
typedef struct { uint8_t r; uint8_t g; uint8_t b; } rgb_color_t;
esp_err_t ws2812_init(int gpio_num, uint16_t num_leds);
esp_err_t ws2812_add_mirror_gpio(int gpio_num);
esp_err_t ws2812_set_pixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b);
esp_err_t ws2812_set_all(uint8_t r, uint8_t g, uint8_t b);
esp_err_t ws2812_set_all_brightness(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness_pct);
esp_err_t ws2812_clear(void);
esp_err_t ws2812_refresh(void);
