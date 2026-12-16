---
id: CTX-ARCH-SYSTEM-001
title: "Luồng xử lý trên hai core"
version: "2.0.0"
status: Active
owner: Kn45nb
language: vi
category: Architecture
updated_at: "2026-12-16T20:52:14+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Luồng xử lý trên hai core

Đối chiếu mã tại `9591329` với [tổng quan và sơ đồ chân](../PROJECT.md#phần-cứng-và-tín-hiệu). Phần này mô tả checkout. Chưa xác định bản nạp trên bo.

## Luồng đang có

1. [main.c](../../main.c) quét GPIO trên Core 0. Khi lệnh chạy được chấp nhận, `sem_release(&wake)` đánh thức Core 1. Yêu cầu dừng thay đổi trạng thái trong bộ điều phối.
2. Core 1 chờ semaphore khi rảnh. Mỗi lần `task_scheduler_step()` trả về true, vòng lặp nghỉ 50 µs trước bước tiếp theo. Khi trả false, Core 1 quay lại chờ.
3. [Bộ điều phối](../modules/INDEX.md#bộ-điều-phối) bảo vệ con trỏ task và trạng thái bằng critical section. Các hàm vòng đời chạy ngoài khóa. Riêng callback bàn giao trong `task_try_commit()` chạy dưới khóa khi trạng thái là RUNNING. Giữ callback ngắn.
4. Task1 gửi hai màn rồi dựng đệm kế tiếp. Task2 thử thời gian. Khi task tự kết thúc hoặc nhận yêu cầu dừng, Core 1 dọn tài nguyên trước khi cho phép chạy lượt mới.

## Ranh giới cần giữ khi thiết kế menu

| Thành phần | Yêu cầu mới | Còn phải quyết định |
| --- | --- | --- |
| Core 0 | Duy trì menu và tiếp nhận mẫu nút kể cả khi Core 1 bận | Ngân sách xử lý mỗi khung, lịch tiêu thụ mẫu và xử lý tràn |
| Kênh lệnh | Tách mục đang xem khỏi task đang chạy, chặn lượt mới khi chưa dọn xong | Cách nhận diện lượt, phản hồi trạng thái và hủy lệnh chờ |
| Core 1 | Một task, mỗi task tự đảm bảo điểm dừng an toàn | Cách ép dừng và báo lỗi theo tài nguyên |
| OLED và DMA | Core 0 giữ màn menu, không ghi đè vùng DMA còn đọc | Phân bổ bus, kênh và đệm cho từng core |

PIO + DMA có thể thu mẫu trong khi CPU vẽ. Nếu CPU xử lý quá muộn, mẫu chưa đọc có thể bị ghi đè. Cần kiểm tra [độ trễ và tràn](../verification/CORE0.md#đo-trên-bo) trước khi kết luận hệ thống nhận đủ lệnh.

Xem [ADR về menu](../decisions/ADR-0001.md), [bảng hành vi nút](../decisions/ADR-0002.md#input-và-điều-hướng) và [các câu hỏi mở](../management/BACKLOG.md).
