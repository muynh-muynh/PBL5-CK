# AGENTS.md — `components/light_driver/` (LED & WS2812B Hardware Driver)

## 1. Bối cảnh & Vai trò
`light_driver` là lớp phần cứng độc lập điều khiển vòng WS2812B 8 LED bằng SPI2 DMA. Module sở hữu trạng thái HSV, gamma xuất, trần công suất, fade logic, hiệu ứng (13 chế độ) và lưu trạng thái bền vững; không gọi ngược vào `main`.

## 2. Thành phần tệp
- `include/light_driver.h`: API tương thích cũ và API effect/speed/readiness mới.
- `light_driver.c`: trạng thái, mutex framebuffer, gamma LUT, nội suy chuyển màu RGB S-curve 280 ms nguyên (không FPU), sóng cosin liên tục sub-pixel (`wave^3`, nền 18%) cho `Halo`, nhịp thở tĩnh tâm 6 nhịp/phút (chu kỳ 10s, đáy 35%) cho `Breath`, vòng cầu vồng 7 sắc xoay theo `Speed` (thuần nguyên) cho `Rainbow`, debounce NVS, task `light_fx` 30 FPS (stack 2560 B), và trạng thái provisioning/reset.
- **13 hiệu ứng** (`light_effect_t`, `LIGHT_FX_COUNT`): `Static`, `Candle`, `Halo`, `Breath`, `Rainbow`, `Wave` (2 sóng sin lệch pha trôi quanh vòng), `Bloom` (bung nở hoa sen từ tâm), `Incense` (nếp khói trầm bay chậm, đuôi 1/2 vòng), `Aurora` (dải màu trôi + hue drift ±50°), `Vigil` (nhịp dập tắt kiểu nến suy niệm 8 s), `Fire` (lửa bập bùng ngẫu nhiên 40–160 ms), `Comet` (đầu sáng đuôi mờ 3/4 vòng), `Twinkle` (sao đêm bật tắt ngẫu nhiên). Tất cả thuần nguyên (integer), chia sẻ bộ đệm candle cho Fire/Twinkle.
- `ws2812_driver.c` / `include/ws2812_driver.h`: mã hóa GRB, DMA buffer và xung LOW khóa trước (60 us) + reset sau (300 us) qua SPI (`data_io_default_level = 0`), hỗ trợ `ws2812_add_mirror_gpio()` để xuất đồng bộ tín hiệu `SPI2 MOSI` ra thêm chân GPIO thứ 2 qua GPIO Matrix.
- `iot_led.c` / `include/iot_led.h`: driver LEDC legacy, giữ để tương thích ứng dụng cũ.

## 3. Luồng hoạt động
`main` gọi `light_driver_init()` với GPIO chính, GPIO đồng bộ tùy chọn (`gpio_ws2812_mirror`), số LED, công suất tối đa và hướng vòng. Driver đọc blob có `version`/kích thước hợp lệ, khởi tạo WS2812 (và ánh xạ mirror GPIO nếu được bật) cùng task effect. Mọi thay đổi trạng thái được khóa mutex, render ra framebuffer rồi đánh dấu dirty; một one-shot timer chỉ ghi NVS sau 2 giây yên tĩnh. Task effect block khi tắt hoặc static ổn định.

## 4. Quy tắc cho Agent & Người phát triển
Giữ HSV lưu ở miền 0–360/0–100 và chỉ gamma ở tầng xuất. Không dùng double/FPU trong vòng lặp frame. Không ghi NVS mỗi lần set. Giữ byte order GRB, DMA-capable buffer và reset tối thiểu 280 us. Effect nội bộ không ghi NVS và phải được ưu tiên hơn effect người dùng.
