# AGENTS.md — `components/app_storage/` (NVS Flash Storage)

## 1. Bối cảnh & Vai trò
`app_storage` bọc NVS mặc định cho Wi-Fi/RainMaker và state của ứng dụng. Module không quyết định khi nào state được ghi; các driver dùng timer debounce để tránh mòn Flash.

## 2. Thành phần tệp
- `app_storage.h`: API init/get/set/erase, khóa NVS tối đa 15 ký tự.
- `app_storage.c`: init, mở namespace, blob get/set/erase và xử lý NVS thiếu trang.

## 3. Luồng hoạt động
`app_main()` gọi init trước Wi-Fi/Cloud. `light_driver` đọc/ghi blob có version sau debounce 2 giây; cấu hình ứng dụng có thể dùng blob riêng và không ghi ở tần suất cao. OTA gọi init lại để kiểm tra NVS.

## 4. Quy tắc cho Agent & Người phát triển
Không lưu mỗi frame hoặc mỗi lần kéo slider. Blob phải kiểm tra version/kích thước ở phía đọc và dùng mặc định an toàn khi không khớp. Không đổi namespace/key vượt giới hạn NVS.
