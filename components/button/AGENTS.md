# AGENTS.md — `components/button/` (Physical Button HAL)

## 1. Bối cảnh & Vai trò
`button` cung cấp HAL `iot_button` cho GPIO/ADC, chống dội và phân loại đơn chạm, đúp chạm, nhấn lặp và nhấn giữ. Firmware Smart Altar Light dùng các sự kiện này để phục vụ người dùng lớn tuổi.

## 2. Thành phần tệp
- `include/iot_button.h` và `iot_button.c`: máy trạng thái sự kiện và callback.
- `include/button_gpio.h`, `button_gpio.c`: đọc nút GPIO active-low/active-high.
- `Kconfig`: chu kỳ quét, debounce, ngưỡng click và ngưỡng long press.

## 3. Luồng hoạt động
`main/app_driver.c` tạo một GPIO button, đăng ký callback cho single click, double click, press repeat và long-press start. Ngưỡng long press mặc định là 8 giây; việc phát hiện vẫn do state machine của HAL, không có polling tự chế trong `main`. Với `BUTTON_TYPE_GPIO`, `iot_button.c` chỉ bật timer quét 5 ms theo sự kiện ngắt GPIO (`GPIO_INTR_LOW_LEVEL`/`GPIO_INTR_HIGH_LEVEL` + `gpio_wakeup_enable`) và tự dừng timer khi nút về trạng thái nghỉ để ESP32-C3 đi vào Light-sleep thực sự.

## 4. Quy tắc cho Agent & Người phát triển
Giữ nguyên debounce/state machine của `iot_button`. Khi cần thay đổi trải nghiệm người dùng, chỉnh Kconfig hoặc callback ở `main`; không tự đọc GPIO trong ứng dụng. `BUTTON_PRESS_REPEAT` có thể cung cấp bộ đếm repeat cho thao tác chu kỳ độ sáng.
