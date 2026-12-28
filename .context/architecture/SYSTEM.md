---
id: CTX-ARCH-SYSTEM-001
title: "Luồng xử lý trên hai core"
version: "2.2.0"
status: Active
owner: Kn45nb
language: vi
category: Architecture
updated_at: "2026-12-28T22:55:21+07:00"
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
| Core 1 | Một task, hủy thường tại điểm an toàn, ép hủy có thể mất dữ liệu | Khả năng khởi động phục hồi và báo lỗi theo tài nguyên |
| OLED và DMA | Core 0 giữ màn menu, không ghi đè vùng DMA còn đọc | Phân bổ bus, kênh và đệm cho từng core |

PIO + DMA có thể thu mẫu trong khi CPU vẽ. Nếu CPU xử lý quá muộn, mẫu chưa đọc có thể bị ghi đè. Cần kiểm tra [độ trễ và tràn](../verification/CORE0.md#đo-trên-bo) trước khi kết luận hệ thống nhận đủ lệnh.

Xem [ADR về menu](../decisions/ADR-0001.md), [bảng hành vi nút](../decisions/ADR-0002.md#input-và-điều-hướng) và [các câu hỏi mở](../management/BACKLOG.md).

## Luồng dự kiến của menu

Core 1 cung cấp Runtime Data của lượt chạy → Core 0 nhận text → Footer hiển thị theo [giới hạn](../decisions/ADR-0004.md#giới-hạn-text). H1 nhận diện lượt đang chạy, Body theo mục đang xem. Cần chốt cơ chế chuyển dữ liệu nhất quán và tránh dùng kết quả của lượt trước.

Chiều ngược lại, Core 0 phân biệt hủy thường và ép hủy. [ADR-0005](../decisions/ADR-0005.md) tách yêu cầu buộc dừng khỏi xác nhận có thể tái sử dụng tài nguyên. API tại mốc đối chiếu chưa có các luồng mới này.

## Khởi động sau Force Stop

Theo [ADR-0008](../decisions/ADR-0008.md), Core 0 reset Core 1 rồi khởi chạy lại vào Emergency Recovery. Core 1 nhận diện lượt bị ngắt, thu hồi tài nguyên và chạy [hàm đặc thù](../modules/INDEX.md#emergency-recovery). Sau đó mới đánh giá khả năng nhận task tiếp. Đây là luồng dự kiến. Cần phân biệt reset thành công, vào được hàm phục hồi và có kết quả phục hồi.

Hai điểm cần kiểm chứng trước khi triển khai 1B:

- [Pico SDK 2.3.1](../../pico-sdk-master/src/rp2_common/pico_multicore/multicore.c) dùng FIFO blocking trong reset và launch. Wrapper chạy khởi tạo theo core trước khi gọi entry. Timeout đặt sau lời gọi blocking không xử lý được trường hợp mắc kẹt bên trong lời gọi đó.
- [task_try_commit](../../.mod/Task/task.c) chạy callback trong critical section. Reset giữa lúc giữ spinlock có thể làm đường phục hồi hoặc menu bị kẹt nếu cần lại khóa này. Cần rà cả khóa SDK. Không mặc định giải phóng mọi khóa hoặc reset khối ngoại vi dùng chung với menu.

## Stack và Recovery Context

Stack lưu ngữ cảnh gọi hàm, thanh ghi và biến cục bộ cần RAM. Khi launch, SDK thiết lập lại Stack Pointer. Nội dung SRAM cũ không phải bản ghi đáng tin cậy để tiếp tục task. Reset riêng Core 1 không bảo đảm DMA đã ngừng truy cập bộ nhớ.

| Câu 2 đang mở | Lợi ích | Điều cần kiểm tra |
| --- | --- | --- |
| A · Dùng lại Normal Stack | Tiết kiệm SRAM, dùng `multicore_launch_core1()` | Stack cũ bị ghi đè. DMA còn truy cập vùng này có thể làm hỏng hàm phục hồi. |
| B · Dành riêng Emergency Stack | Có thể dùng `multicore_launch_core1_with_stack()` với vùng tĩnh dùng chung cho các lần phục hồi | Tốn SRAM, cần định cỡ và bảo đảm DMA không ghi vào vùng này. Không tự giải quyết khóa, Heap hoặc IRQ. |

4 KiB là ví dụ cho B, khoảng 1,52% của 264 KiB SRAM. Chưa chọn phương án, chưa đo mức dùng Stack hay xác minh dung lượng còn trống trong ELF.

Recovery Context là thông tin nhận diện lượt và tài nguyên cần phục hồi, tách khỏi Stack thực thi. Đề xuất lưu ID task, ID lượt, tài nguyên đã nhận và thao tác cuối trong vùng riêng, phát hiện bản ghi dở và tra hàm từ bảng cố định. Cần thiết kế cách xử lý khi thông tin này không còn tin cậy.
