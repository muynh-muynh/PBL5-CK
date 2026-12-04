# AGENTS.md — `components/wifi_provisioning/` (ESP-IDF v6.0.2 Provisioning Shim)

## 1. Bối cảnh & Vai trò
Trên ESP-IDF v6.0.2, component `wifi_provisioning` cũ đã được chuyển thành `espressif/network_provisioning`. Component `wifi_provisioning` này đóng vai trò header-only shim để ánh xạ toàn bộ các kiểu và hàm `wifi_prov_*` mà `app_wifi.c` sử dụng sang `network_prov_*` mới nhất mà không phải viết lại `app_wifi.c`.

## 2. Thành phần tệp
- `CMakeLists.txt`: Khai báo `REQUIRES espressif__network_provisioning nvs_flash esp_wifi esp_event esp_netif`.
- `include/wifi_provisioning/manager.h`: Ánh xạ `wifi_prov_mgr_*` → `network_prov_mgr_*`.
- `include/wifi_provisioning/scheme_ble.h`: Ánh xạ `wifi_prov_scheme_ble*` → `network_prov_scheme_ble*`.
- `include/wifi_provisioning/scheme_softap.h`: Ánh xạ `wifi_prov_scheme_softap*` → `network_prov_scheme_softap*`.

## 3. Luồng hoạt động
Khi `app_wifi.c` include `wifi_provisioning/manager.h` hoặc `scheme_ble.h`, preprocessor tự động chuyển các lời gọi API sang `espressif__network_provisioning` tại thời điểm biên dịch (zero runtime overhead).

## 4. Quy tắc cho Agent & Người phát triển
- Không xóa component này nếu vẫn sử dụng `components/app_wifi/`.
- Nếu nâng cấp `app_wifi.c` dùng trực tiếp `network_provisioning/*` trong tương lai, mới có thể gỡ bỏ shim này.
