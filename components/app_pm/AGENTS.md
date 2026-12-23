# AGENTS.md — `components/app_pm/` (Power Management & Optimizer)

## 1. Bối cảnh & Vai trò
`app_pm` tối ưu hóa mức tiêu thụ điện năng, xung nhịp CPU và trạng thái ngủ cho thiết bị cắm nguồn 24/7 như đèn bàn thờ. Module phối hợp **DFS (Dynamic Frequency Scaling 40–160 MHz)**, **FreeRTOS Tickless Idle Light-sleep**, **PM Lock**, **GPIO Wakeup**, và **Wi-Fi Max Modem Power Save**.

## 2. Thành phần tệp
- `include/app_pm.h`: API `app_pm_init()`, `app_pm_lock_acquire()`, `app_pm_lock_release()`, `app_pm_is_locked()`, `app_pm_print_stats()`.
- `app_pm.c`: Cấu hình `esp_pm_configure()`, quản lý `s_light_pm_lock` (`ESP_PM_NO_LIGHT_SLEEP`), thiết lập GPIO đánh thức, đăng ký handler `WIFI_EVENT_STA_START` để bật `WIFI_PS_MAX_MODEM`, và in thống kê `esp_pm_dump_locks(stdout)` + Wi-Fi PS ra terminal.

## 3. Luồng hoạt động
1. **Khởi tạo (`app_pm_init(wakeup_gpio)`)**:
   - Cấu hình DFS `min_freq_mhz = 40`, `max_freq_mhz = 160`, `light_sleep_enable = true` (khi bật `CONFIG_FREERTOS_USE_TICKLESS_IDLE`).
   - Tạo lock `s_light_pm_lock` loại `ESP_PM_NO_LIGHT_SLEEP` với tên `"light_driver"`.
   - Cấu hình `wakeup_gpio` kích hoạt ở mức thấp (`GPIO_INTR_LOW_LEVEL`) để đánh thức chip tức thì khi người dùng nhấn nút lúc đang Light-sleep.
   - Khi Wi-Fi STA khởi động (`WIFI_EVENT_STA_START`), đặt `esp_wifi_set_ps(WIFI_PS_MAX_MODEM)` cho phép Baseband/MAC ngủ giữa các chu kỳ DTIM Beacon.
2. **Phối hợp theo trạng thái đèn**:
   - **Khi đèn BẬT**: `app_driver.c` gọi `app_pm_lock_acquire()` để giữ xung nhịp ổn định cho giao tiếp LED SPI2 DMA (cấm vào Light-sleep).
   - **Khi đèn TẮT**: `app_driver.c` gọi `app_pm_lock_release()`, cho phép chip tự hạ xung xuống 40 MHz và đi vào Light-sleep khi rảnh rỗi (ngưỡng `CONFIG_FREERTOS_IDLE_TIME_BEFORE_SLEEP=2` ticks).

## 4. Quy tắc cho Agent & Người phát triển
- Trong `CMakeLists.txt`, phải khai báo `REQUIRES esp_driver_gpio` (chuẩn ESP-IDF v6.0.2, không dùng `driver` chung chung khi project có `set(COMPONENTS ...)`).
- Giữ tham số `wakeup_gpio` truyền từ `main` để `app_pm` không phụ thuộc vào header `board_*.h`.
