# AGENTS.md — `components/app_storage/` (NVS Flash Storage)

## 1. Bối cảnh & Vai trò
`app_storage` đóng gói việc khởi tạo và đọc/ghi bộ nhớ bền vững **NVS (Non-Volatile Storage)** trên Flash. NVS lưu trữ thông tin Wi-Fi credentials, chứng chỉ RainMaker/Claiming, và cấu hình cục bộ của thiết bị.

## 2. Thành phần tệp
- `app_storage.h`: Prototype `app_storage_init()` và các hàm helper lưu/đọc key-value trong NVS.
- `app_storage.c`: Triển khai `nvs_flash_init()` kèm cơ chế tự động xóa và khởi tạo lại phân vùng `nvs` nếu phát hiện phân vùng bị đầy trang (`ESP_ERR_NVS_NO_FREE_PAGES`) hoặc sai phiên bản (`ESP_ERR_NVS_NEW_VERSION_FOUND`).

## 3. Luồng hoạt động
1. Được gọi đầu tiên trong `app_main()` thông qua `app_storage_init()`.
2. Cũng được `app_ota` gọi lại trong Phase 1 OTA Diagnostics để xác nhận phân vùng NVS còn hoạt động tốt sau khi nâng cấp firmware.

## 4. Quy tắc cho Agent & Người phát triển
- Luôn đảm bảo `app_storage_init()` chạy trước `app_wifi_init()` và `app_cloud_init()`.
- Không lưu dữ liệu tần suất cao (ví dụ mỗi giây) trực tiếp vào NVS để tránh mòn Flash.
