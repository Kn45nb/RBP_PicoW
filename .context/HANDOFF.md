---
id: CTX-HANDOFF-001
title: "RBP_PicoW — Session Handoff"
version: "2.3.0"
status: Active
owner: Kn45nb
language: vi
updated_at: "2026-12-26T22:05:00+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Bàn giao cho phiên tiếp theo

**Kiến trúc Shared Project Context v2 đã hoàn tất ở local.** Khi nhận `Context Resume`, kiểm tra checkout rồi trở lại [thảo luận UX/UI menu Core 0](#điểm-dừng) theo yêu cầu mới nhất của Kn45nb.

## Mở checkout

1. Đọc [AGENTS](../AGENTS.md) → [INDEX](INDEX.md#extended-core) → [PROJECT](PROJECT.md) → [WORKFLOW](conventions/WORKFLOW.md) → [PROGRESS v2](management/PROGRESS.md) → HANDOFF. Sau đó tra [ánh xạ nguồn](INDEX.md#ánh-xạ-khi-chuyển-đổi) nếu gặp đường dẫn cũ.
2. Xác định gốc dự án và [Device](devices/INDEX.md#nhận-diện-khi-chuyển-máy). Máy ghi bàn giao là `KN45N-RC14-UD`. Bí danh `Device-L` chưa được xác nhận. Chỉ thao tác trong checkout, ưu tiên đường dẫn tương đối.
3. Kiểm tra `git status --short --branch --untracked-files=all`, `git log -1 --oneline` và diff. Ngày 26/12/2026, nhánh `Menu-task-🤯` tại `9098908` đã chứa đợt 015–027. Đợt 028–040 mới lưu local, chưa commit lúc bàn giao. Chưa xác minh GitHub hoặc máy khác.

## Đã có gì

| Luồng | Kết quả và bằng chứng |
| --- | --- |
| Shared Project Context | 001–002 thiết lập AGENTS và INDEX. 003–005 thiết lập [quyền](governance/PERMISSIONS.md), [bảo mật](governance/SECURITY.md) và [phạm vi](governance/ACCESS_POLICY.md). 006–008 chuẩn hóa quy trình, [lập trình](conventions/CODING.md) và [tài liệu](conventions/DOCUMENTATION.md). 009–011 cập nhật PROJECT, PROGRESS và HANDOFF. Từ 012 đã đồng bộ điều hướng và chuyển nguồn theo [INDEX](INDEX.md). |
| Firmware | [main.c](../main.c) quét nút theo lịch 1 ms. A/B gọi trực tiếp Task1/2, ButtonC dừng. [Bộ điều phối](../.mod/Task/task.c) chạy tối đa một task trên Core 1. [Task1](../.mod/Task1/task1.c) thử hai OLED DMA theo lịch 30 Hz, [Task2](../.mod/Task2/task2.c) thử thời gian. Menu, PIO Input, Task3 và lệnh ép dừng mới chưa được triển khai. |

Đợt chuyển đổi v2 chỉ thay đổi tài liệu. Chưa build lại, nạp hoặc đo trên Pico trong đợt này. Xem [bằng chứng kiểm chứng](management/PROGRESS.md#bằng-chứng-và-giới-hạn-kiểm-chứng) và [kinh nghiệm](knowledge/MEMORY.md#sự-cố-và-bằng-chứng).

## Thiết kế cần giữ

- **Core 0** sở hữu OLED menu 128 × 64 riêng, nhận nút qua PIO + DMA, dựng và truyền Full Frame liên tục với mục tiêu 30 FPS kể cả khi Core 1 bận. Ý tưởng bàn giao OLED cho Task1 trong [tài liệu lịch sử](../PROJECT_CONTEXT.md) đã được thay thế.
- **Menu** theo [ADR-0004](decisions/ADR-0004.md). H1 cho task đang chạy, H2 dành cho thông tin hệ thống sau này, Body cho mục đang xem, Footer một dòng. Icon vuông 40 × 40 viền bốn góc. Text English tĩnh, giới hạn 10 / 3 × 13 / 20 ký tự. Thông số menu dùng `// Hằng/Biến`.
- **Input** bỏ qua dưới 100 ms, xử lý nhấn ngắn khi nhả từ 100 đến hết 3.000 ms, nhấn giữ khi trên 3.000 ms. A/C trái/phải, giữ tự cuộn 300 ms/mục. A+C đồng thời ít nhất 100 ms chọn Sleeping.
- **B** ngắn chạy mục chọn khi rảnh, yêu cầu hủy an toàn tại đúng task đang chạy, nháy `!` ba lần trên H1 khi chọn mục khác lúc bận. B giữ yêu cầu ép dừng task đang chạy ở mọi vị trí. A/C hợp lệ khi B còn chờ phải hủy thao tác B và điều hướng, tránh lệnh muộn. Xem [quyết định Input](decisions/ADR-0002.md#input-và-điều-hướng).
- **Core 1** chạy một task mỗi lượt, cung cấp Runtime Data. [ADR-0005](decisions/ADR-0005.md) cho phép ép hủy dù có thể hỏng dữ liệu. Vẫn phải xác minh tài nguyên sẵn sàng trước lượt mới. Cơ chế phục hồi chưa chốt.

## Điểm dừng

### Tiếp tục UX/UI Core 0

Mở [việc tiếp theo](management/BACKLOG.md#tiếp-tục-ngay--thảo-luận-uxui-core-0). Hỏi về thời lượng Busy (đề xuất 600 ms) và [ưu tiên H1](decisions/ADR-0007.md#chưa-chốt), sau đó thảo luận Footer và Runtime Data. Giữ B trên 3.000 ms ép hủy từ mọi mục vẫn có hiệu lực.

Giữ [chuyển mục 200 ms](decisions/ADR-0006.md), viền cố định và [Press Animation 167 ms](decisions/ADR-0007.md) thay đảo màu. [TaskTemplate](modules/INDEX.md#tasktemplate) chỉ làm mẫu, Task0 chạy như task thường. Tiếp tục Q&A, chưa viết C.

Còn mở phản hồi Core 1, xung đột B với A/C ở ngưỡng giữ, tràn DMA, Sleeping và cách phục hồi khi ép hủy. Xem [luồng hai core](architecture/SYSTEM.md) và [kế hoạch thử](verification/CORE0.md).

### Đồng bộ tài liệu

Khi cần chuyển máy, đối chiếu các tệp mới và diff, trình riêng commit cùng danh sách tệp và thông điệp. Xin duyệt đồng bộ nhánh, sau đó xác minh commit và sáu bước khởi động ở máy nhận. Khi có xung đột, giữ cả hai bản kèm nguồn và mốc thời gian.

## Quyền khi tiếp tục

Mọi Device dùng chung chính sách dự án. Khi đổi máy hoặc mở phiên mới, T1–T4 hết hiệu lực. Chỉ kế thừa T5 đã ghi nhận theo [quy định chuyển máy](governance/PERMISSIONS.md#thời-hạn-và-chuyển-máy). Quyền tự duyệt một lần kết thúc khi hoàn thành kiến trúc Context v2. Không kế thừa cho firmware, thao tác Git hoặc lần sửa tài liệu sau.

Theo [quy trình phê duyệt](conventions/WORKFLOW.md#phân-tích-và-phê-duyệt), AI tự phân tích chi tiết và trình ngắn gọn các ý chính. Duyệt riêng từng tệp Context. Với thiết kế mới, chờ xác nhận khi chuyển từ thảo luận sang kết luận rồi sang viết code. Thay đổi logic task, phần cứng, cấu hình hệ thống và thao tác Git cần quyền tương ứng.
