# AGENTS.md — `components/app_ota/` (OTA Upgrade & Diagnostics)

## 1. Bối cảnh & Vai trò
`app_ota` đăng ký RainMaker OTA và 2-phase rollback diagnostics cho các thiết bị lắp cao. Module không biết chi tiết GPIO; phần cứng được kiểm tra qua callback từ `main`.

## 2. Thành phần tệp
- `include/app_ota.h`: API `app_ota_enable()` và callback health check.
- `app_ota.c`: cấu hình OTA, chứng chỉ nhúng và diagnostic state machine.
- `server.crt`: CA của OTA server.

## 3. Luồng hoạt động
Ở Phase 1, diagnostic gọi callback `light_driver_is_ready()` được truyền từ `main`, rồi kiểm tra NVS. Ở Phase 2 sau MQTT thành công, bản OTA được xác nhận hợp lệ và hủy rollback.

## 4. Quy tắc cho Agent & Người phát triển
Không trả về healthy cố định. Luôn include `esp_event.h` trước `esp_rmaker_ota.h`. Giữ callback công khai và hai phân vùng OTA; không thêm bí mật/chứng chỉ mới.
