# AGENTS.md — `components/app_ota/` (OTA Upgrade & 2-Phase Rollback)

## 1. Bối cảnh & Vai trò
`app_ota` phụ trách cập nhật firmware từ xa qua **ESP RainMaker OTA** (`OTA_USING_PARAMS`) kèm cơ chế tự kiểm tra sức khỏe 2 pha (**2-Phase Rollback Diagnostics**), giúp đèn bàn thờ lắp đặt ở vị trí cao hoặc tại chùa/nhà thờ cập nhật an toàn và tự quay về bản cũ nếu bản mới bị lỗi khởi động hoặc mất kết nối Cloud.

## 2. Thành phần tệp
- `include/app_ota.h`: Định nghĩa callback `app_ota_hw_check_cb_t` và hàm `app_ota_enable()`.
- `app_ota.c`: Cài đặt `app_ota_diagnostic()` và đăng ký chứng chỉ server OTA.
- `server.crt`: Chứng chỉ CA xác thực kết nối HTTPS tải firmware OTA (được nhúng vào binary qua `EMBED_TXTFILES`).

## 3. Luồng hoạt động
1. **Đăng ký (`app_ota_enable`)**:
   - Gọi sau `app_cloud_init()` và trước `app_cloud_start()`.
   - Truyền `ota_server_cert` và hàm chẩn đoán `app_ota_diagnostic` vào `esp_rmaker_ota_enable(&ota_config, OTA_USING_PARAMS)`.
2. **Kiểm tra sau khi reboot sang phân vùng OTA mới (`app_ota_diagnostic`)**:
   - **Phase 1 (`OTA_DIAG_STATE_INIT`)**: Gọi callback `s_hw_check_cb()` (kiểm tra driver LED) và `app_storage_init()` (kiểm tra toàn vẹn NVS). Trả `OTA_DIAG_STATUS_FAIL` nếu lỗi để bootloader rollback.
   - **Phase 2 (`OTA_DIAG_STATE_POST_MQTT`)**: Khi kết nối lại được MQTT RainMaker Cloud thành công, trả `OTA_DIAG_STATUS_SUCCESS` để xác nhận firmware hợp lệ và hủy trạng thái pending-verify.

## 4. Quy tắc cho Agent & Người phát triển
- Yêu cầu cờ `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` trong `sdkconfig.defaults` và 2 phân vùng `ota_0`, `ota_1` trong `partitions.csv`.
- Luôn include `esp_event.h` trước `esp_rmaker_ota.h` khi chỉnh sửa `app_ota.c` (do macro `ESP_EVENT_DECLARE_BASE` trong `esp_rmaker_ota.h`).
