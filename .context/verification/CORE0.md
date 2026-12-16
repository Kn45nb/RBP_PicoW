---
id: CTX-VER-CORE0-001
title: "Kế hoạch kiểm thử menu Core 0"
version: "2.0.0"
status: Active
owner: Kn45nb
language: vi
category: Verification
updated_at: "2026-12-16T20:52:14+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Kế hoạch kiểm thử menu Core 0

**Chưa chạy.** Ca thử dự kiến cho [menu](../decisions/ADR-0001.md) và [Input](../decisions/ADR-0002.md). Chỉ triển khai khi có quyền tương ứng. Ghi kết quả vào [PROGRESS](../management/PROGRESS.md#bằng-chứng-và-giới-hạn-kiểm-chứng) kèm commit, Device, bản nạp, điều kiện, số lần thử, kết quả và sai lệch.

## Kiểm tra logic

| Ca | Kích thích | Kết quả mong đợi |
| --- | --- | --- |
| IN-01 | Nhả từng nút sau 99, 100, 3.000 và 3.001 ms | Lần lượt bỏ qua, ngắn, ngắn, giữ. Nhả sau giữ không phát thêm lệnh ngắn. |
| IN-02 | A tại đầu, C tại cuối, giữ qua nhiều mục | Vòng qua biên, cuộn 300 ms/mục khi giữ và dừng khi nhả. |
| IN-03 | A và C chồng 99 rồi 100 ms trong hai ca riêng | Ca đầu chưa chọn Sleeping. Ca sau chọn một lần và tiêu thụ tổ hợp. |
| IN-04 | Khi rảnh nhấn B ngắn, sau đó thử lại ở cùng task và ở mục khác khi đang bận | Gửi chạy khi rảnh. Khi bận, đúng mục yêu cầu dừng an toàn, khác mục hiện `!` giữa màn và không đổi task. |
| IN-05 | Giữ B trên 3.000 ms khi đang xem mục khác | Một yêu cầu ép dừng cho task đang chạy. Không phát thêm lệnh khi nhả. |
| IN-06 | A hoặc C hợp lệ khi B còn chờ | Điều hướng và hủy B. Giữ tiếp hoặc nhả B không gửi lệnh muộn. |
| RUN-01 | Yêu cầu chạy trong lúc dọn tài nguyên hoặc khi dọn lỗi | Chặn lượt mới cho đến khi xác nhận an toàn. |

Trường hợp A/C bắt đầu ở 2.950 ms của B, task kết thúc khi giữ B, B giữ khi rảnh và input trong chuyển cảnh cần [chốt hành vi](../management/BACKLOG.md#cần-làm-rõ-trước-triển-khai) trước khi đánh giá.

## Đo trên bo

1. So sánh lúc menu đứng yên, đang chuyển cảnh và khi Core 1 bận. Đếm khung truyền hoàn tất trong thời gian đo, ghi phân bố khoảng cách khung và số khung trễ. Mục tiêu 30 FPS tương ứng khoảng 33,33 ms/khung.
2. Phát chuỗi nút đã biết trong lúc dựng và truyền khung. Đối chiếu mẫu, sự kiện, thời điểm phát lệnh và phản hồi. Kiểm tra mất mẫu, lặp lệnh, mức đầy vòng đệm và tình huống CPU đọc muộn.
3. Xác minh thời điểm DMA ngừng đọc trước khi ghi lại đệm và thu hồi kênh. Thử lỗi bus và ép dừng sau khi có quy trình an toàn riêng cho từng task. Chưa có tiêu chí phục hồi hoặc giới hạn độ trễ được chốt.

Phân biệt kiểm thử logic, build ELF, tạo UF2 và đo trên Pico. Xem [môi trường build](../devices/KN45N-RC14-UD.md#môi-trường-build).
