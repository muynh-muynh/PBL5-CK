# AGENTS.md — `components/qrcode/` (ESP-IDF v6.0.2 QR Code Shim)

## 1. Bối cảnh & Vai trò
`qrcode` là component cầu nối (shim) giúp mã nguồn `app_wifi` cũ (vốn gọi API `qrcode_display()`) biên dịch và chạy mượt mà trên gói `espressif/qrcode` hiện đại của ESP-IDF v6.0.2.

## 2. Thành phần tệp
- `CMakeLists.txt`: Đăng ký file nguồn từ `managed_components/espressif__qrcode`.
- `include/qrcode.h`: Include header gốc của `espressif__qrcode` và định nghĩa hàm inline `qrcode_display(const char *text)` ánh xạ sang `esp_qrcode_generate()`.

## 3. Luồng hoạt động
Khi `app_wifi.c` cần in mã QR cấu hình BLE Provisioning lên terminal UART, lời gọi `qrcode_display()` sẽ được chuyển tiếp tới `esp_qrcode_generate()` với cấu hình mặc định `ESP_QRCODE_CONFIG_DEFAULT()`.

## 4. Quy tắc cho Agent & Người phát triển
- Giữ nguyên component này với tên `qrcode` trong `components/` để ghi đè độ ưu tiên (override) lên `espressif__qrcode` trong `managed_components/`.
