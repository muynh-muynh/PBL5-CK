#pragma once
#include "driver/gpio.h"
#define LIGHT_BUTTON_GPIO 0
#define LIGHT_BUTTON_ACTIVE_LEVEL 0
#define LIGHT_WS2818_GPIO 4
#define LIGHT_WS2818_GPIO_2 GPIO_NUM_NC
#define LIGHT_WS2818_NUM_LEDS 8
#define LIGHT_MAX_BRIGHTNESS_PCT 60
#define LIGHT_RING_START_OFFSET 0
#define LIGHT_RING_REVERSE false
/* GPIO4 -> ~330 ohm resistor -> WS2812 DIN; power ring from 5V, common GND. */
