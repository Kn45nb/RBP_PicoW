---
id: CTX-DEC-INDEX-001
title: "Quyết định thiết kế"
version: "2.3.0"
status: Active
owner: Kn45nb
language: vi
category: Decisions
updated_at: "2026-12-28T22:54:28+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Quyết định thiết kế

Nguồn gồm Q&A ngày 24, 26 và 28/12/2026 và [trao đổi đã ghi ngày 13/12/2026](../DECISIONS.md). Các ADR dưới đây ghi yêu cầu cho firmware mới. Đối chiếu [mã hiện hành](../architecture/SYSTEM.md) trước khi kết luận một chức năng đã chạy.

## Đã xác nhận

| ADR | Phạm vi | Hiệu lực |
| --- | --- | --- |
| [0001](ADR-0001.md) | Menu Core 0, OLED và phân công Core 1 | Đã chốt yêu cầu |
| [0002](ADR-0002.md) | Nút, ngưỡng thời gian và yêu cầu dừng | Đã chốt hành vi trong bảng |
| [0003](ADR-0003.md) | Chính sách quyền đa Device | Áp dụng theo 003 + B |
| [0004](ADR-0004.md) | Split Layout, icon, font và giới hạn text | Thay yêu cầu chữ chạy trong ADR-0001 |
| [0005](ADR-0005.md) | Runtime Data, hủy an toàn và ép hủy | Bổ sung ADR-0002, phân công phục hồi theo ADR-0008 |
| [0006](ADR-0006.md) | Animation icon và chuyển mục | Bổ sung ADR-0001 và ADR-0004 |
| [0007](ADR-0007.md) | Press Animation và H1 | Thay đảo màu và vị trí Busy trong ADR-0001, ADR-0002 |
| [0008](ADR-0008.md) | Force Stop và Emergency Recovery | Bổ sung ADR-0005. Đã chốt phân công, còn mở Stack và phục hồi lỗi |

## Đề xuất đã được thay thế

- Ý tưởng trong [tài liệu cũ](../../PROJECT_CONTEXT.md) chuyển OLED menu từ Core 0 sang Task1 đã được thay bằng quyền sở hữu riêng của Core 0.
- C điều hướng phải thay cho ButtonC dừng. Cách cũ gọi trực tiếp A/B, khóa 500 ms và hành vi task thử chỉ dùng để hiểu firmware cũ.
- Chọn PIO + DMA sau khi so sánh polling, chia nhỏ việc vẽ, ngắt timer và ngắt GPIO. Chọn Full Frame liên tục sau khi so sánh cập nhật vùng, page, so sánh buffer và cache.
- Ngưỡng giữ là **trên** 3.000 ms. A+C tính từ lúc cả hai cùng được giữ, khác với khoảng cách giữa hai cạnh nhấn. B giữ ép dừng được ở mọi vị trí, thay thế đề xuất giới hạn tại đúng mục.

## Còn ở mức đề xuất

- PIO 1.000 Hz, mỗi mẫu một từ 32 bit, vòng 256 mẫu (1.024 byte, khoảng 256 ms), chống dội riêng 5 ms, hai đệm truyền DMA, OLED menu trên I²C0. Chưa chốt cách đóng gói, lịch xử lý và ngoại vi cụ thể. PIO lấy mẫu độc lập, CPU vẫn phải xử lý trước khi ghi đè.
- Lưu định danh lượt chạy lúc nhấn B, hủy thao tác chờ khi lượt đó kết thúc, chờ nhả sau khi hủy. Hoãn quyết định ép dừng nếu A/C đang chờ đủ 100 ms là đề xuất cần chốt.
- Các lựa chọn đồ họa, thông báo và trạng thái chi tiết nằm trong [TODO](../management/BACKLOG.md).

Khi chốt quyết định mới, ghi nguồn, lý do, hệ quả và phạm vi vào ADR kế tiếp. Khi thay thế một ADR, liên kết hai chiều và ghi rõ phần còn hiệu lực. Số ADR độc lập với mã duyệt.
