# AGENTS.md — `main/` (Application Entry & Hardware Glue)

## 1. Bối cảnh & Vai trò
`main/` là tầng điều phối trung tâm của firmware **Smart Altar Light** (`PBL5-CK`). Module này gắn kết phần cứng cụ thể (ESP32-C3 / ESP32-S3, nút Boot, dải LED WS2812B) với các module nghiệp vụ trong `components/` mà không tạo phụ thuộc vòng.

## 2. Thành phần tệp
- `app_main.c`: Điểm vào `app_main()`, khởi tạo tuần tự toàn bộ hệ thống và chạy vòng lặp heartbeat mỗi 60 giây.
- `app_driver.c`: Điều khiển dải LED WS2812B qua `light_driver`, xử lý sự kiện nút nhấn vật lý (`iot_button`), phối hợp `app_pm_lock_*`, ghi sự kiện `ESP_DIAG_EVENT`, và đồng bộ trạng thái ngược lên `app_cloud`.
- `include/app_priv.h`: Giá trị mặc định cho đèn bàn thờ (`DEFAULT_POWER=true`, `DEFAULT_HUE=35`, `DEFAULT_SATURATION=85`, `DEFAULT_BRIGHTNESS=40`) và prototype các hàm driver.
- `include/board_esp32c3_devkitc.h` & `include/board_esp32s3_devkitc.h`: Ánh xạ chân GPIO theo từng target chip (tự chọn qua `CMakeLists.txt` thành macro `DEVELOPMENT_BOARD`).
- `idf_component.yml`: Khai báo phụ thuộc IDF Component Manager (`espressif/esp_rainmaker`, `espressif/esp_insights`, `espressif/qrcode`).

## 3. Luồng hoạt động
1. **Khởi động (`app_main`)**:
   `app_storage_init()` → `app_pm_init(LIGHT_BUTTON_GPIO)` → `app_driver_init()` → `app_wifi_init()` → `app_cloud_init(&cloud_cfg)` → `app_ota_enable(ota_hw_health_check)` → `app_insights_enable()` → `app_cloud_start()` → `app_wifi_start(POP_TYPE_RANDOM)`.
2. **Điều khiển từ Cloud / Local / Schedule**:
   `app_cloud` gọi callback `app_light_set_power()`, `app_light_set_brightness()`, `app_light_set_hue()`, `app_light_set_saturation()` đăng ký từ `main`.
3. **Điều khiển từ nút nhấn vật lý (`app_driver.c`)**:
   - **1 chạm (`BUTTON_SINGLE_CLICK`)**: Đảo trạng thái BẬT/TẮT, cập nhật `app_pm` lock và gọi `app_cloud_report_power()`.
   - **2 chạm (`BUTTON_DOUBLE_CLICK`)**: Đổi màu theo mảng `s_preset_hues[]` và gọi `app_cloud_report_hsv()`.
   - **Nhấn giữ (`BUTTON_LONG_PRESS_START`)**: Nháy đỏ và gọi `esp_rmaker_factory_reset()`.

## 4. Quy tắc cho Agent & Người phát triển
- Không viết trực tiếp logic MQTT, OTA hay PM vào `main/`; hãy đặt trong module tương ứng ở `components/` và nối qua callback.
- Khi đổi chân GPIO hoặc số lượng LED thực tế cho sản phẩm đèn bàn thờ, chỉ sửa trong `include/board_*.h`.
