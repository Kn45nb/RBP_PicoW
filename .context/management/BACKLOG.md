---
id: CTX-MGMT-BACKLOG-001
title: "Việc còn lại và câu hỏi cần chốt"
version: "2.2.0"
status: Active
owner: Kn45nb
language: vi
category: Management
updated_at: "2026-12-26T22:05:00+07:00"
updated_by: Codex
device: "KN45N-RC14-UD"
---

# Việc còn lại và câu hỏi cần chốt

Nguồn kế nhiệm [TODO ngày 13/12](../TODO.md). Khi cập nhật TODO, ghi việc đang mở tại đây và kết quả đã kiểm chứng ở [PROGRESS](PROGRESS.md).

## Trạng thái Context

- [x] Hoàn thành sáu bước Extended Core và phân tách tài liệu theo [INDEX](../INDEX.md). Giữ đường dẫn lịch sử để đối chiếu.
- [x] Xác nhận Context v2 trong commit local `0221dba`.
- [ ] Khi được duyệt, xác minh đồng bộ trên GitHub và mở đủ sáu bước tại checkout khác.

## Tiếp tục ngay · Thảo luận UX/UI Core 0

- [x] Chọn Split Layout, H1/H2, Body B1, I2-D, T4, FT2, English và Footer một dòng. M4/D4/R1 thay chữ chạy. Xem [ADR-0004](../decisions/ADR-0004.md).
- [x] Xác định yêu cầu [Runtime Data và ép hủy](../decisions/ADR-0005.md), gồm chấp nhận rủi ro mất dữ liệu.
- [x] [ADR-0006](../decisions/ADR-0006.md) chốt A5, E3, viền B1, cách quay lại mục do task chọn, S3, T3 và ngắt chuyển cảnh khi có điều hướng mới. Kn45nb và trợ lý cùng thiết kế bitmap sau.
- [x] [TaskTemplate](../modules/INDEX.md#tasktemplate) chỉ làm mẫu (C1). Task0 là demo chạy như task thông thường.
- [x] [ADR-0007](../decisions/ADR-0007.md) chốt Press Animation, SP1, ST1, ER3, V2 và Busy nháy ba lần trên H1.
- [ ] **Tiếp theo** — Xác nhận thời lượng Busy đề xuất 600 ms và [thứ tự ưu tiên H1](../decisions/ADR-0007.md#chưa-chốt). Làm rõ khi trạng thái đổi giữa lúc nháy, lúc STOP_REQUESTED và sau khi yêu cầu ép hủy.
- [ ] Chốt ưu tiên Footer giữa F2/F3 và Runtime Data, khi duyệt mục khác, khi task kết thúc hoặc không có dữ liệu. Thiết kế API, tần suất và đồng bộ. H2 Demo_Fun1 phát triển sau.

## Cần làm rõ trước triển khai

- [ ] Chốt nét góc, font phụ, kích thước vùng, đường cong chuyển cảnh, mã lỗi và bitmap. Xác định cách thử chuyển mục khi menu chỉ có Task0.
- [ ] Phân xử khi A/C bắt đầu ở 2.950 ms của B nhưng chưa đủ 100 ms lúc B vượt ngưỡng. Xét cả nhiễu, A+C trong khi đang cuộn, B giữ khi rảnh và task tự xong khi đang giữ. Làm rõ B trong lúc đổi mục, giữ quy tắc ngắt ngay với điều hướng mới.
- [ ] Xác định PIO, DMA, tần số mẫu, chống dội, cách chống tràn và duy trì DMA, bus menu, thời điểm dựng/gửi và xử lý khung trễ. Chốt tín hiệu phản hồi của Core 1 để Core 0 biết task, lượt chạy và kết quả dừng.
- [ ] Chờ mô tả Sleeping. Để riêng nội dung Task1–3, cơ chế buộc dừng và phục hồi RAM/DMA/SD, phục hồi OLED và bus bị giữ thấp.
- [ ] Tổng hợp sơ đồ trạng thái, bố cục và bảng hành vi để người dùng xác nhận trước khi viết C. Khi được phép triển khai, kiểm tra biên 99/100/3.000/3.001 ms, tổ hợp chồng 99/100 ms, cuộn vòng, hủy B, chống lệnh trùng, từ chối khi bận, rồi build và đo trên bo nếu có.

Đối chiếu [ADR](../decisions/INDEX.md) và [kế hoạch kiểm thử](../verification/CORE0.md) trước khi chuyển sang code.

## Đồng bộ và thiết bị

- [ ] Xác nhận bí danh Device-L, các máy khác, vai trò và đường dẫn khi người dùng cung cấp. Xem [DEVICES](../devices/INDEX.md).
- [ ] Kiểm tra commit và nhánh chứa bộ nhớ khi chuyển máy. Thư mục công cụ và cache build riêng từng máy.
