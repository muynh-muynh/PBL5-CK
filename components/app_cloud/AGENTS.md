# AGENTS.md — `components/app_cloud/` (Cloud Control, Local Control & Schedules)

## 1. Bối cảnh & Vai trò
`app_cloud` quản lý toàn bộ giao tiếp đám mây **ESP RainMaker**, điều khiển cục bộ **Local Control** (HTTP/HTTPS + mDNS trong mạng LAN), đồng bộ thời gian SNTP, lập lịch ngoại tuyến (Offline Scheduling), và dịch vụ hệ thống (Reboot / Factory Reset). Do dùng thiết bị chuẩn `esp_rmaker_lightbulb_device_create()`, module này tương thích sẵn với **Google Home / Google Assistant** thông qua liên kết tài khoản RainMaker Cloud.

## 2. Thành phần tệp
- `include/app_cloud.h`: Định nghĩa `app_cloud_callbacks_t`, `app_cloud_config_t` và API công khai.
- `app_cloud.c`: Khởi tạo RainMaker Node, tạo thiết bị `Lightbulb` với các tham số chuẩn (`Power`, `Brightness`, `Hue`, `Saturation`), xử lý `write_cb()`, kích hoạt SNTP/Timezone/Schedule/System Service.

## 3. Luồng hoạt động
1. **Khởi tạo (`app_cloud_init`)**:
   - Lưu bảng callback từ `main` (`set_power`, `set_brightness`, `set_hue`, `set_saturation`).
   - Tạo Node `"Smart Altar Light"` (type `"Lightbulb"`) và device chuẩn kèm 4 tham số HSV + Power.
   - Kích hoạt `esp_rmaker_time_sync_init("pool.ntp.org")`, `esp_rmaker_timezone_service_enable()`, `esp_rmaker_schedule_enable()`, `esp_rmaker_system_service_enable(NULL)`.
   - Local Control tự động bật nhờ cờ `CONFIG_ESP_RMAKER_LOCAL_CTRL_AUTO_ENABLE=y` trong `sdkconfig.defaults`.
2. **Khởi chạy (`app_cloud_start`)**:
   - Gọi `esp_rmaker_start()` sau khi `app_ota_enable()` và `app_insights_enable()` đã đăng ký xong.
3. **Nhận lệnh (`write_cb`)**:
   - Phân biệt nguồn lệnh qua `ctx->src` (Cloud / Local / Schedule), điều phối xuống callback phần cứng tương ứng và gọi `esp_rmaker_param_update_and_report()` để đồng bộ Device Shadow.
4. **Báo cáo thay đổi cục bộ**:
   - `app_cloud_report_power()` và `app_cloud_report_hsv()` được `app_driver.c` gọi khi người dùng bấm nút vật lý.

## 4. Quy tắc cho Agent & Người phát triển
- Giữ `app_cloud` độc lập hoàn toàn với phần cứng LED/GPIO; mọi tác động phần cứng đi qua `app_cloud_callbacks_t`.
- Nếu bổ sung tính năng đặc thù theo `target-customer.md` (ví dụ chế độ ánh nến, hiệu ứng hào quang, hẹn giờ tắt an toàn), thêm param tùy chỉnh vào `s_light_device` và mở rộng `app_cloud_callbacks_t`.
