# AGENTS.md — `main/` (Application Entry & Hardware Glue)

## 1. Bối cảnh & Vai trò
`main` là tầng điều phối trung tâm của Smart Altar Light, nối board ESP32-C3/S3, nút iot_button, light_driver, PM, storage và cloud qua callback một chiều. MQTT/OTA/PM implementation vẫn nằm trong component tương ứng.

## 2. Thành phần tệp
- `app_main.c`: khởi tạo storage, PM, driver, Wi-Fi, Cloud, **app_sync (ESP-NOW)**, OTA và Insights; lấy snapshot thật sau khi driver khôi phục NVS; in thống kê tiết kiệm điện (`app_pm_print_stats()`) mỗi 5 giây.
- `app_driver.c`: callback nút 1/2/3 chạm và giữ 8 giây, preset, auto-off/auto-on (bước 1 phút), PM lock và callback cloud.
- `app_driver.c` (phần đồng bộ đôi): `app_driver_sync_init()` gọi sau `app_cloud_init`; broadcast trạng thái sau mỗi thay đổi (`sync_broadcast_now`), nhận mirror (áp nguyên trạng thái đèn kia) và lệnh đôi Nghi lễ (bật/tắt/đổi hiệu ứng); API `app_driver_sync_*` + `app_light_set_sync_mode()`.
- `include/app_priv.h`: mặc định, state snapshot và prototype ứng dụng.
- `include/board_*.h`: GPIO vòng LED (gồm `LIGHT_WS2818_GPIO` chính và `LIGHT_WS2818_GPIO_2` đồng bộ tùy chọn)/nút, trần công suất và hướng vòng.

## 3. Luồng hoạt động
`app_driver_init()` khởi tạo iot_button và light_driver, sau đó nạp Power/Hue/Saturation/Brightness/Effect/Speed thực. `app_main()` truyền snapshot vào `app_cloud_config_t`. `app_driver_set_state()` bỏ qua lệnh bật lặp lại khi đèn đã bật để không làm gián đoạn hiệu ứng chuyển màu mượt. Một chạm đảo Power; hai chạm xoay 10 preset (`Candle` vàng nến, `Halo` vàng kim, `Static` trắng ấm 80%, `Breath` xanh lam 50%, `Vigil` thánh đường, `Aurora` Bắc Cực, `Incense` khói trầm, `Fire` đom đóm, `Bloom` hoa sen nở, `Twinkle` sao đêm) và đồng bộ Power/Brightness/HSV/Effect lên cloud; press repeat từ lần thứ ba xoay độ sáng và báo cáo Brightness về cloud; giữ đủ 8 giây nháy đỏ rồi factory reset. Auto-off và Auto-on (0–240 phút, tối thiểu 1 phút) dùng `esp_timer` độc lập; PM lock chỉ nhả sau fade-out cuối.

## 4. Quy tắc cho Agent & Người phát triển
Không viết logic MQTT/OTA/PM trong main. Chỉ thay đổi wiring trong board header. Không dùng polling GPIO riêng. Khi đổi callback hoặc API phải cập nhật header và AGENTS tương ứng. Firmware không xử lý lịch Âm; backend/app chuyển sang lịch Dương.
