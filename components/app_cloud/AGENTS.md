# AGENTS.md — `components/app_cloud/` (Cloud Control, Local Control & Schedules)

## 1. Bối cảnh & Vai trò
`app_cloud` quản lý RainMaker, Local Control, SNTP, lịch ngoại tuyến, System Service và thiết bị chuẩn `Lightbulb` để giữ tương thích Google Home/Assistant. Module không biết GPIO hay driver LED.

## 2. Thành phần tệp
- `include/app_cloud.h`: callbacks và cấu hình mặc định cho Power/Brightness/Hue/Saturation/Effect/Speed/AutoOffMin/AutoOnMin.
- `app_cloud.c`: tạo device, tham số chuẩn (`esp_rmaker_standard_params.h`) & tùy chỉnh, `bulk_write_cb` gộp các tham số trong 1 gói lệnh và API báo cáo trạng thái (`power`, `brightness`, `hsv`, `effect`, `auto_off`, `auto_on`).

## 3. Luồng hoạt động
`main` truyền trạng thái đã khôi phục và callbacks vào `app_cloud_init()`. `bulk_write_cb()` nhận toàn bộ tham số của gói lệnh từ Cloud, Local hoặc SCHEDULE trong một lần gọi, áp dụng màu/độ sáng/hiệu ứng trước `Power` và báo cáo gộp bằng `esp_rmaker_report_updated_params()`. Effect là dropdown Static/Candle/Halo/Breath/Rainbow; Speed 1–10; AutoOffMin & AutoOnMin 0–240 phút bước 1 phút (đồng bộ với `altar_webapp/`). System Service được bật bằng struct `esp_rmaker_system_serv_config_t` hợp lệ (không truyền `NULL`). Lịch Âm chạy ở `altar_webapp/` rồi quy đổi sang ngày Dương để ghi lịch RainMaker.

## 4. Quy tắc cho Agent & Người phát triển
Không gọi trực tiếp phần cứng, MQTT riêng hoặc GPIO trong module này. Giữ bốn param chuẩn Lightbulb. Khi thêm param phải đặt cờ READ|WRITE để lịch và Local Control ghi được, đồng thời thêm hàm report tương ứng. Nếu phiên RainMaker cung cấp Scenes, bật ở đây; nếu không, ghi rõ trong báo cáo.

**Cập nhật 2026-12-23**: thêm param `SyncMode` (dropdown `Independent`/`Mirror`/`Ritual`, callback `set_sync_mode` một chiều) và mở rộng `Effect` lên 13 giá trị khớp `LIGHT_FX_COUNT` của `light_driver`.
