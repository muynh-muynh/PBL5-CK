/* Smart Altar Light WS2812B driver.
 * The high-level light driver owns the state/effect engine; this module only
 * owns the DMA-capable GRB transport. */
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_rom_gpio.h"
#include "soc/spi_periph.h"
#include "ws2812_driver.h"

static const char *TAG = "ws2812_driver";
#define WS2812_SPI_HOST SPI2_HOST
#define WS2812_SPI_CLOCK_HZ 3200000
#define WS2812_LEAD_RESET_BYTES 24 /* 60 us guaranteed LOW before frame */
#define WS2812_RESET_BYTES 120     /* 300 us guaranteed LOW latch after frame */
static const uint8_t s_lut[4] = {0x88, 0x8e, 0xe8, 0xee};
static spi_device_handle_t s_spi;
static rgb_color_t *s_pixels;
static uint8_t *s_dma;
static uint16_t s_count;
static size_t s_dma_size;

static void encode(uint8_t v, uint8_t *out) { out[0] = s_lut[(v >> 6) & 3]; out[1] = s_lut[(v >> 4) & 3]; out[2] = s_lut[(v >> 2) & 3]; out[3] = s_lut[v & 3]; }

esp_err_t ws2812_init(int gpio_num, uint16_t num_leds)
{
    if (s_spi) return ESP_OK;
    if (gpio_num < 0 || num_leds == 0) return ESP_ERR_INVALID_ARG;
    s_count = num_leds; s_dma_size = WS2812_LEAD_RESET_BYTES + (size_t)num_leds * 12U + WS2812_RESET_BYTES;
    s_pixels = calloc(num_leds, sizeof(*s_pixels));
    s_dma = heap_caps_calloc(1, s_dma_size, MALLOC_CAP_DMA);
    if (!s_pixels || !s_dma) { free(s_pixels); free(s_dma); s_pixels = NULL; s_dma = NULL; return ESP_ERR_NO_MEM; }
    spi_bus_config_t bus = {.mosi_io_num = gpio_num, .miso_io_num = -1, .sclk_io_num = -1, .quadwp_io_num = -1, .quadhd_io_num = -1, .data_io_default_level = 0, .max_transfer_sz = (int)s_dma_size};
    esp_err_t err = spi_bus_initialize(WS2812_SPI_HOST, &bus, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) goto fail;
    spi_device_interface_config_t dev = {.clock_speed_hz = WS2812_SPI_CLOCK_HZ, .mode = 0, .spics_io_num = -1, .queue_size = 1};
    err = spi_bus_add_device(WS2812_SPI_HOST, &dev, &s_spi);
    if (err != ESP_OK) { spi_bus_free(WS2812_SPI_HOST); goto fail; }
    ESP_LOGI(TAG, "WS2812 ready: GPIO%d, %u pixels", gpio_num, num_leds);
    return ws2812_refresh();
fail:
    free(s_pixels); free(s_dma); s_pixels = NULL; s_dma = NULL; return err;
}

esp_err_t ws2812_add_mirror_gpio(int gpio_num)
{
    if (!s_spi) return ESP_ERR_INVALID_STATE;
    if (gpio_num <= 0 || !GPIO_IS_VALID_OUTPUT_GPIO(gpio_num)) return ESP_ERR_INVALID_ARG;
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << gpio_num),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&io_conf);
    if (err != ESP_OK) return err;
    gpio_set_level((gpio_num_t)gpio_num, 0);
    esp_rom_gpio_connect_out_signal((gpio_num_t)gpio_num, spi_periph_signal[WS2812_SPI_HOST].spid_out, false, false);
    ESP_LOGI(TAG, "WS2812 mirror output ready: GPIO%d", gpio_num);
    return ws2812_refresh();
}

esp_err_t ws2812_set_pixel(uint16_t i, uint8_t r, uint8_t g, uint8_t b) { if (!s_pixels || i >= s_count) return ESP_ERR_INVALID_ARG; s_pixels[i] = (rgb_color_t){r,g,b}; return ESP_OK; }
esp_err_t ws2812_set_all(uint8_t r, uint8_t g, uint8_t b) { if (!s_pixels) return ESP_ERR_INVALID_STATE; for (uint16_t i=0;i<s_count;i++) s_pixels[i]=(rgb_color_t){r,g,b}; return ESP_OK; }
esp_err_t ws2812_set_all_brightness(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness_pct)
{
    if (brightness_pct > 100) brightness_pct = 100;
    return ws2812_set_all((uint8_t)((uint16_t)r * brightness_pct / 100U),
                          (uint8_t)((uint16_t)g * brightness_pct / 100U),
                          (uint8_t)((uint16_t)b * brightness_pct / 100U));
}

esp_err_t ws2812_clear(void) { return ws2812_set_all(0,0,0); }
esp_err_t ws2812_refresh(void)
{
    if (!s_spi || !s_dma || !s_pixels) return ESP_ERR_INVALID_STATE;
    uint8_t *p = s_dma;
    memset(p, 0, WS2812_LEAD_RESET_BYTES);
    p += WS2812_LEAD_RESET_BYTES;
    for(uint16_t i=0;i<s_count;i++){ encode(s_pixels[i].g,p);p+=4; encode(s_pixels[i].r,p);p+=4; encode(s_pixels[i].b,p);p+=4; }
    memset(p,0,WS2812_RESET_BYTES);
    spi_transaction_t tx={.length=s_dma_size*8,.tx_buffer=s_dma};
    return spi_device_transmit(s_spi,&tx);
}
