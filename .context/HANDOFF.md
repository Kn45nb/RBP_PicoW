---
id: CTX-HANDOFF-001
title: "RBP_PicoW — Session Handoff"
version: "2.1.0"
status: Active
owner: Kn45nb
language: vi
updated_at: "2026-12-16T20:52:14+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Bàn giao cho phiên tiếp theo

**Kiến trúc Shared Project Context v2 đã hoàn tất ở local.** Khi nhận `Context Resume`, kiểm tra checkout rồi trở lại [thảo luận UX/UI menu Core 0](#điểm-dừng) theo yêu cầu mới nhất của Kn45nb.

## Mở checkout

1. Đọc [AGENTS](../AGENTS.md) → [INDEX](INDEX.md#extended-core) → [PROJECT](PROJECT.md) → [WORKFLOW](conventions/WORKFLOW.md) → [PROGRESS v2](management/PROGRESS.md) → HANDOFF. Sau đó tra [ánh xạ nguồn](INDEX.md#ánh-xạ-khi-chuyển-đổi) nếu gặp đường dẫn cũ.
2. Xác định gốc dự án và [Device](devices/INDEX.md#nhận-diện-khi-chuyển-máy). Máy ghi bàn giao là `KN45N-RC14-UD`. Bí danh `Device-L` chưa được xác nhận. Chỉ thao tác trong checkout, ưu tiên đường dẫn tương đối.
3. Kiểm tra `git status --short --branch --untracked-files=all`, `git log -1 --oneline` và thay đổi liên quan. Khi hoàn tất kiến trúc, nhánh local `Menu-task-🤯` ở `9591329` (bộ nhớ v1), sau mốc `5b8092b` của bản bàn giao trước. Các thay đổi v2 đang ở local, chưa commit. Chưa xác minh bản trên GitHub hoặc máy khác. Kiểm tra cả tệp mới chưa được Git theo dõi khi so sánh hai máy.

## Đã có gì

| Luồng | Kết quả và bằng chứng |
| --- | --- |
| Shared Project Context | 001–002 thiết lập AGENTS và INDEX. 003–005 thiết lập [quyền](governance/PERMISSIONS.md), [bảo mật](governance/SECURITY.md) và [phạm vi](governance/ACCESS_POLICY.md). 006–008 chuẩn hóa quy trình, [lập trình](conventions/CODING.md) và [tài liệu](conventions/DOCUMENTATION.md). 009–011 cập nhật PROJECT, PROGRESS và HANDOFF. Từ 012 đã đồng bộ điều hướng và chuyển nguồn theo [INDEX](INDEX.md). |
| Firmware | [main.c](../main.c) quét nút theo lịch 1 ms. A/B gọi trực tiếp Task1/2, ButtonC dừng. [Bộ điều phối](../.mod/Task/task.c) chạy tối đa một task trên Core 1. [Task1](../.mod/Task1/task1.c) thử hai OLED DMA theo lịch 30 Hz, [Task2](../.mod/Task2/task2.c) thử thời gian. Menu, PIO Input, Task3 và lệnh ép dừng mới chưa được triển khai. |

Đợt chuyển đổi v2 chỉ thay đổi tài liệu. Chưa build lại, nạp hoặc đo trên Pico trong đợt này. Xem [bằng chứng kiểm chứng](management/PROGRESS.md#bằng-chứng-và-giới-hạn-kiểm-chứng) và [kinh nghiệm](knowledge/MEMORY.md#sự-cố-và-bằng-chứng).

## Thiết kế cần giữ

- **Core 0** sở hữu OLED menu 128 × 64 riêng, nhận nút qua PIO + DMA, dựng và truyền Full Frame liên tục với mục tiêu 30 FPS kể cả khi Core 1 bận. Ý tưởng bàn giao OLED cho Task1 trong [tài liệu lịch sử](../PROJECT_CONTEXT.md) đã được thay thế.
- **Menu** vòng tròn, có icon và mô tả. Giữ hiệu ứng trượt ngang, phóng to mục chọn, icon động, chữ chạy và đảo màu xác nhận. Riêng thông số menu Core 0 dùng `// Hằng/Biến` theo [quy ước dự án](conventions/CODING.md#áp-dụng-cho-rbp_picow).
- **Input** bỏ qua dưới 100 ms, xử lý nhấn ngắn khi nhả từ 100 đến hết 3.000 ms, nhấn giữ khi trên 3.000 ms. A/C trái/phải, giữ tự cuộn 300 ms/mục. A+C đồng thời ít nhất 100 ms chọn Sleeping.
- **B** ngắn chạy mục chọn khi rảnh, yêu cầu hủy an toàn tại đúng task đang chạy, báo `!` giữa màn khi chọn mục khác lúc bận. B giữ yêu cầu ép dừng task đang chạy ở mọi vị trí. A/C hợp lệ khi B còn chờ phải hủy thao tác B và điều hướng, tránh lệnh muộn. Xem [quyết định Input](decisions/ADR-0002.md#input-và-điều-hướng).
- **Core 1** chạy một task mỗi lượt. Chờ lượt trước kết thúc và thu hồi tài nguyên an toàn trước khi nhận lượt mới. Nội dung Task1–3 sẽ viết mới. Task1 dùng OLED riêng là ví dụ.

## Điểm dừng

### Tiếp tục UX/UI Core 0

Mở [câu hỏi UX/UI](management/BACKLOG.md#tiếp-tục-ngay--thảo-luận-uxui-core-0). Thảo luận bằng tiếng Việt, có thể phác thảo bố cục để chốt chuyển động icon, chuyển cảnh, ngôn ngữ và người tạo bitmap. Carousel ba icon và Ease-In-Out 200 ms vẫn là đề xuất.

Cần phân xử khi B vượt 3 giây trong lúc A/C chưa đủ 100 ms, xử lý tràn DMA và xác định phản hồi trạng thái bận/dừng. Đọc [API task](../.mod/Task/task.h), [driver](../.lib/SSD1308/ssd1308.c) và [CMake](../CMakeLists.txt) khi phân tích. Chờ Kn45nb mô tả Sleeping và cơ chế ép dừng từng task có RAM, DMA hoặc lưu trữ ngoài. Chưa chốt phân bổ ngoại vi.

Tham khảo [luồng hai core](architecture/SYSTEM.md), [giao diện module](modules/INDEX.md) và [kế hoạch thử](verification/CORE0.md). Giữ riêng hiện trạng, yêu cầu được duyệt và phương án chờ xác nhận.

### Đồng bộ tài liệu

Khi cần chuyển máy, đối chiếu các tệp mới và diff, trình riêng commit cùng danh sách tệp và thông điệp. Xin duyệt đồng bộ nhánh, sau đó xác minh commit và sáu bước khởi động ở máy nhận. Khi có xung đột, giữ cả hai bản kèm nguồn và mốc thời gian.

## Quyền khi tiếp tục

Mọi Device dùng chung chính sách dự án. Khi đổi máy hoặc mở phiên mới, T1–T4 hết hiệu lực. Chỉ kế thừa T5 đã ghi nhận theo [quy định chuyển máy](governance/PERMISSIONS.md#thời-hạn-và-chuyển-máy). Quyền tự duyệt một lần kết thúc khi hoàn thành kiến trúc Context v2. Không kế thừa cho firmware, thao tác Git hoặc lần sửa tài liệu sau.

Theo [quy trình phê duyệt](conventions/WORKFLOW.md#phân-tích-và-phê-duyệt), AI tự phân tích chi tiết và trình ngắn gọn các ý chính. Duyệt riêng từng tệp Context. Với thiết kế mới, chờ xác nhận khi chuyển từ thảo luận sang kết luận rồi sang viết code. Thay đổi logic task, phần cứng, cấu hình hệ thống và thao tác Git cần quyền tương ứng.
