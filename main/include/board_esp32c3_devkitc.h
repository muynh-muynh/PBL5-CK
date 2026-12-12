#pragma once
#include "driver/gpio.h"
#define LIGHT_BUTTON_GPIO 9
#define LIGHT_BUTTON_ACTIVE_LEVEL 0
#define LIGHT_WS2818_GPIO 4
#define LIGHT_WS2818_GPIO_2 5
#define LIGHT_WS2818_NUM_LEDS 8
#define LIGHT_MAX_BRIGHTNESS_PCT 60
#define LIGHT_RING_START_OFFSET 0
#define LIGHT_RING_REVERSE false
/* GPIO4 & GPIO5 (synced mirror) -> ~330 ohm resistors -> WS2812 DIN1/DIN2; power rings from 5V, common GND. */
