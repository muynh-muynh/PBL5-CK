# AGENTS.md — `components/button/` (Physical Button HAL)

## 1. Bối cảnh & Vai trò
`button` (`iot_button`) là lớp HAL xử lý nút nhấn vật lý (hỗ trợ cả GPIO và ADC button) với cơ chế chống dội (debounce) bằng software timer và phân loại đa cử chỉ: nhấn đơn, nhấn đúp, nhấn lặp, nhấn giữ. Đây là thành phần cốt lõi để đảm bảo người lớn tuổi sử dụng đèn bàn thờ trực tiếp không cần điện thoại.

## 2. Thành phần tệp
- `include/iot_button.h` & `iot_button.c`: Máy trạng thái sự kiện nút nhấn (`BUTTON_SINGLE_CLICK`, `BUTTON_DOUBLE_CLICK`, `BUTTON_PRESS_REPEAT`, `BUTTON_LONG_PRESS_START`, `BUTTON_LONG_PRESS_HOLD`).
- `include/button_gpio.h` & `button_gpio.c`: Đọc mức logic GPIO.
- `include/button_adc.h` & `button_adc.c`: Đọc nút nhấn thang điện trở ADC.
- `Kconfig`: Cấu hình chu kỳ quét và ngưỡng thời gian nhấn giữ/nhấn đúp.

## 3. Luồng hoạt động
1. `app_driver_init()` gọi `iot_button_create(&btn_cfg)` với `BUTTON_TYPE_GPIO` và chân `LIGHT_BUTTON_GPIO`.
2. Đăng ký các callback bằng `iot_button_register_cb()` cho từng sự kiện (`BUTTON_SINGLE_CLICK`, `BUTTON_DOUBLE_CLICK`, `BUTTON_LONG_PRESS_START`).
3. Timer nội bộ định kỳ lấy mẫu chân GPIO, lọc nhiễu và phát sự kiện tới callback tương ứng.

## 4. Quy tắc cho Agent & Người phát triển
- Giữ nguyên logic chống dội trong `iot_button.c`; không tự viết vòng lặp polling GPIO ở `main/`.
- Nếu mạch sản phẩm thật dùng nút cảm ứng (Touch/Active-High), chỉ cần chỉnh `LIGHT_BUTTON_ACTIVE_LEVEL` trong `board_*.h`.
