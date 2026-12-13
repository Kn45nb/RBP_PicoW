# Bàn giao cho phiên Codex tiếp theo

Cập nhật 2026-12-13T22:58:00+07:00 · Device `KN45N-RC14-UD`

**Bắt đầu ở bước thảo luận UX/UI menu Core 0 trên OLED 128 × 64.** Kn45nb vừa chốt menu vòng tròn, cuộn cố định 300 ms/mục và muốn thông số menu trong `// Hằng/Biến`. Lượt tiếp theo nên hỏi về bố cục và animation bằng tiếng Việt, kèm phác thảo nếu hữu ích. Chờ xác nhận khi chuyển từ thảo luận sang kết luận rồi sang code.

## Mở checkout

1. Đọc [AGENTS.md](../AGENTS.md) và toàn bộ bộ nhớ theo hướng dẫn. Xác định máy theo [DEVICES](DEVICES.md), kiểm tra nhánh, HEAD và thay đổi cục bộ. Dùng đường dẫn tương đối trong dự án.
2. Lúc bàn giao, nhánh `Menu-task-🤯` xuất phát từ `5b8092b`, cùng mốc local với `main` trước thay đổi tài liệu. Xác minh branch và bản đồng bộ thực tế trên máy mới. Máy quan sát được `KN45N-RC14-UD`, chưa rõ có phải Device-L.
3. Xem [PROJECT](PROJECT.md) về firmware, [PROGRESS](PROGRESS.md) về bằng chứng và [MEMORY](MEMORY.md) về kinh nghiệm. [PROJECT_CONTEXT.md](../PROJECT_CONTEXT.md) lưu phương án cũ. Ưu tiên [DECISIONS](DECISIONS.md) cho menu mới, [CONVENTIONS](CONVENTIONS.md) cho quy ước.

## Đã có gì

- [main.c](../main.c) vẫn quét nút 1 ms, A/B chạy trực tiếp, C dừng. [Bộ điều phối](../.mod/Task/task.c) chạy một task trên Core 1. [API](../.mod/Task/task.h) chưa cung cấp truy vấn trạng thái đầy đủ cho menu.
- [Task1](../.mod/Task1/task1.c) thử hai OLED DMA ở lịch 30 Hz, [Task2](../.mod/Task2/task2.c) thử thời gian. Xem [driver](../.lib/SSD1308/ssd1308.c) để hiểu truyền bất đồng bộ và [CMake](../CMakeLists.txt) để hiểu module. Chưa triển khai menu, PIO Input, Task3 hay lệnh ép dừng mới.
- Đã thiết lập bộ nhớ dự án. Phiên này chỉ sửa tài liệu. Chưa kiểm tra firmware trên bo.

## Thiết kế cần giữ

Core 0 sở hữu OLED menu riêng, Full Frame 30 FPS liên tục, PIO + DMA nhận nút, menu vẫn hoạt động khi Core 1 bận. Menu có icon và mô tả, trượt ngang, phóng to, icon động, chữ chạy và đảo màu. Task1–3 sẽ viết mới, mở rộng về sau. Mỗi lúc một task, không tự chuyển sang task khác khi đang bận.

Dưới 100 ms là nhiễu. Từ 100 đến hết 3.000 ms là nhấn ngắn khi nhả. Trên 3.000 ms là giữ. A/C trái/phải, giữ để tự cuộn. A+C cùng giữ đủ 100 ms chọn Sleeping. B ngắn chạy khi rảnh, hủy an toàn tại đúng task đang chạy, báo `!` ở giữa khi chọn mục khác. B giữ yêu cầu ép dừng lượt đang chạy ở mọi vị trí. A/C hợp lệ khi B còn chờ phải hủy thao tác B an toàn và điều hướng, tránh phát lệnh B muộn.

## Điểm dừng

Xem [TODO](TODO.md) để tiếp tục năm lựa chọn UX/UI gồm bố cục, chuyển động icon, chuyển cảnh, ngôn ngữ và người tạo bitmap. Carousel ba icon và Ease-In-Out 200 ms mới là đề xuất. Cần giải quyết ca B vượt 3 giây khi A/C chưa xác thực, trạng thái bận/dừng và xử lý tràn DMA. Để người dùng mô tả Sleeping và quy trình ép dừng từng task sau. Tránh tự đổi logic task, phân bổ phần cứng, cấu hình hệ thống hoặc biến đề xuất thành yêu cầu. Giữ nguyên chỉ dẫn C và nội dung ngoài phạm vi công việc.
