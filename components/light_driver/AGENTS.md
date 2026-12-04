# AGENTS.md — `components/light_driver/` (LED & WS2812B Hardware Driver)

## 1. Bối cảnh & Vai trò
`light_driver` là lớp trừu tượng phần cứng điều khiển đèn, hỗ trợ hai kiến trúc đầu ra: dải LED địa chỉ **WS2812B / NeoPixel** qua **Hardware SPI2 DMA @ 3.2 MHz** (`ws2812_driver.c`) và đèn LED PWM đa kênh qua **LEDC** (`iot_led.c`). Trong dự án Smart Altar Light hiện tại, `light_driver` vận hành ở chế độ WS2812B SPI2 DMA.

## 2. Thành phần tệp
- `include/light_driver.h` & `light_driver.c`: API cấp cao (`light_driver_init()`, `light_driver_set_hsv()`, `light_driver_set_switch()`, `light_driver_blink_start()`, `light_driver_breath_start()`).
- `include/ws2812_driver.h` & `ws2812_driver.c`: Bộ điều khiển WS2812B dùng SPI2 DMA (không dùng bit-banging CPU, tránh sai timing khi chạy Wi-Fi/BLE).
- `include/iot_led.h` & `iot_led.c`: Bộ điều khiển PWM LEDC kèm gamma/fade cho đèn RGB/CCT truyền thống.

## 3. Luồng hoạt động
1. `app_driver_init()` truyền `light_driver_config_t` (với `gpio_ws2812` và `num_leds`) vào `light_driver_init()`.
2. Khi nhận lệnh đổi màu hoặc độ sáng (`light_driver_set_hsv(h, s, v)`), `light_driver` quy đổi hệ màu HSV sang RGB và đẩy buffer qua `ws2812_driver` bằng SPI2 DMA.
3. Khi tắt đèn (`light_driver_set_switch(false)`), toàn bộ LED được xuất mức 0 và `app_driver` nhả PM lock.

## 4. Quy tắc cho Agent & Người phát triển
- Khi phát triển các hiệu ứng đặc thù cho đèn bàn thờ (ví dụ: *ánh nến lập lòe*, *vòng hào quang chuyển sắc chậm*, *PWM LED công suất 12V/24V*), có thể mở rộng thêm hiệu ứng trong `light_driver.c` hoặc cấu hình chân PWM qua `iot_led.c`.
- Vì SPI2 DMA phụ thuộc clock bus APB, cần giữ `app_pm_lock_acquire()` trong lúc đèn đang bật.
