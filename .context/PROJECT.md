# RBP_PicoW · Bản đồ dự án

Cập nhật 2026-12-13T22:58:00+07:00 · Device `KN45N-RC14-UD`

Firmware C cho Raspberry Pi Pico W (RP2040), tác giả @Kn45nb. Repo `Kn45nb/RBP_PicoW`. Mốc đối chiếu `5b8092b` gồm lần hợp nhất PR #3 từ `2OLED` tại `44abe6e` và tài liệu bàn giao. Xem [tiến độ](PROGRESS.md) để biết nhánh làm việc.

## Firmware tại mốc đối chiếu

| Tệp | Vai trò |
| --- | --- |
| [main.c](../main.c) | Core 0 quét GPIO mỗi 1 ms, điều khiển LED CYW43, gửi lệnh. Core 1 ngủ trên semaphore, thức dậy gọi bộ điều phối từng bước, nghỉ 50 µs giữa các bước còn việc. |
| [task.h](../.mod/Task/task.h), [task.c](../.mod/Task/task.c) | Một `task_t` đang hoạt động, gồm bảng `task_ops_t` và trạng thái riêng. Critical section bảo vệ trạng thái và bàn giao ngắn qua `task_try_commit()`. |
| [task1.c](../.mod/Task1/task1.c) | Thử hai OLED song song, hình vuông quay thuận 5 giây/vòng và bộ đếm giây. Hai cặp đệm DMA A/B. Lỗi một màn có thể kết thúc cả task. |
| [task2.c](../.mod/Task2/task2.c) | Thử giữ lượt tối đa 1.000 ms, có thể dừng sớm. Task3 chưa có trong cây mã. |
| [ssd1308.h](../.lib/SSD1308/ssd1308.h), [ssd1308.c](../.lib/SSD1308/ssd1308.c) | Driver có đường truyền chờ và bất đồng bộ. Task1 dùng open → prepare → submit → transfer_status → close. Font hiện có chữ số. |
| [CMakeLists.txt](../CMakeLists.txt) | Target `main`, danh sách nguồn, đường dẫn header và liên kết SDK. Khi thêm module cần cập nhật khai báo build. |

Nút kéo lên, nhấn mức thấp. A GP10 và B GP11 gọi trực tiếp Task1/2, khóa riêng 500 ms. ButtonC GP12 dừng sau 5 ms ổn định và cần nhả ổn định 5 ms. A+B cùng lượt quét báo 3 nháy, chọn task khác khi bận báo 2 nháy. LED thường 1 Hz, nháy nhanh sáng 100 ms và nghỉ 100 ms giữa các nháy.

Hai SSD1308 128 × 64 đơn sắc, cùng địa chỉ 7 bit `0x3C`, bus 400 kHz. OLED 1 dùng I²C0 GP4/GP5, OLED 2 dùng I²C1 GP6/GP7 theo thứ tự SDA/SCL. Một ảnh 1.024 byte, 8 trang. Xem [README](../README.md) về đấu nối và build.

## Đích phát triển

Core 0 quản lý menu mặc định và OLED riêng, nhận A/B/C qua PIO + DMA, gửi yêu cầu cho Core 1. Danh mục dự kiến mở rộng từ Task1–3. Nội dung task sẽ viết mới. Xem [quyết định](DECISIONS.md) và [bàn giao](HANDOFF.md). [PROJECT_CONTEXT.md](../PROJECT_CONTEXT.md) lưu giai đoạn trước, gồm đề xuất bàn giao OLED đã bị thay thế.

Mã dự án theo [LICENSE](../LICENSE), các thành phần SDK có giấy phép riêng.
