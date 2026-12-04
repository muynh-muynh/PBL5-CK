# AGENTS.md — `components/app_insights/` (ESP Insights Remote Diagnostics)

## 1. Bối cảnh & Vai trò
`app_insights` cung cấp khả năng giám sát từ xa (**ESP Insights**) lên RainMaker Dashboard: ghi nhận log lỗi/cảnh báo/sự kiện (`ERROR | WARNING | EVENT`), số liệu Heap/Wi-Fi RSSI, và tự động tải **ELF Core Dump** lên Cloud sau khi thiết bị crash và khởi động lại. Module dùng chung kênh MQTT của RainMaker để tiết kiệm ~30–40 KB SRAM.

## 2. Thành phần tệp
- `include/app_insights.h`: Prototype `app_insights_enable()`.
- `app_insights.c`: Đăng ký custom transport dùng chung `esp_rmaker_mqtt_publish()`, cầu nối sự kiện `RMAKER_MQTT_EVENT_PUBLISHED` → `INSIGHTS_EVENT_TRANSPORT_SEND_SUCCESS`, và kích hoạt `esp_insights_enable()`.

## 3. Luồng hoạt động
1. **Khởi tạo (`app_insights_enable`)**:
   - Phải gọi **sau** `app_cloud_init()` (đã có `node_id`) và **trước** `app_cloud_start()`.
   - Đăng ký `rmaker_common_event_handler` lắng nghe `RMAKER_COMMON_EVENT / RMAKER_MQTT_EVENT_PUBLISHED`.
   - Đăng ký `insights_mqtt_data_send` qua `esp_insights_transport_register()`.
   - Gọi `esp_insights_enable()` với `APP_INSIGHTS_LOG_TYPE = ERROR | WARNING | EVENT`.
2. **Gửi Telemetry & Core Dump**:
   - Khi hệ thống phát sinh `ESP_LOGE`, `ESP_LOGW`, `ESP_DIAG_EVENT(...)` hoặc đến chu kỳ gửi Metrics, dữ liệu được đóng gói và đẩy lên topic `node/<node_id>/diagnostics/from-node` qua socket TLS dùng chung của RainMaker.
   - Nếu xảy ra Panic/Crash, phân vùng `coredump` (64KB trong `partitions.csv`) lưu bản ELF và Insights tự động gửi lên Cloud ở lần kết nối lại kế tiếp.

## 4. Quy tắc cho Agent & Người phát triển
- Khi nạp firmware lên mạch thật để debug Crash, luôn giữ gói `.zip` sinh ra trong `build/smart_altar_light-v1.0.0.zip` khớp với bản firmware đang chạy để Dashboard giải mã đúng stack trace.
- Không mở thêm kết nối HTTPS/MQTT riêng trong `app_insights` để tránh tràn RAM nội trên ESP32-C3.
