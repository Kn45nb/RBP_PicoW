# Tiến độ và kiểm chứng

Cập nhật 2026-12-13T22:58:00+07:00 · Device `KN45N-RC14-UD`

## Mốc trước khi tạo bộ nhớ

- `74acc57` thêm bộ điều phối liên core, `7ade33e` và `12f7b32` chuyển hai task sang vòng đời chung, `f39f3a1` bổ sung DMA và vẽ giây, `948989e` làm rõ nội dung thử.
- `44abe6e` hợp nhất PR #3 từ `2OLED`. `5b8092b` thêm [PROJECT_CONTEXT.md](../PROJECT_CONTEXT.md). Bàn giao cũ ghi từng build thành công và thử một số ca vòng đời trên máy. Device thực hiện các lượt đó chưa xác nhận.
- Người dùng đã chọn mô hình menu, quy tắc nút, hiệu ứng, cuộn vòng 300 ms/mục. Đang thảo luận bố cục. Mã ở mốc đối chiếu vẫn là firmware thử hai OLED.

## Phiên thiết lập bộ nhớ · 2026-12-13 · KN45N-RC14-UD

- Khi bắt đầu, checkout sạch trên `Menu-task-🤯`, HEAD `5b8092b`. Các tham chiếu local `main`, `origin/main` và `origin/Menu-task-🤯` cùng mốc. Đây là ảnh chụp local trước khi thêm tài liệu.
- Đã rà mã ứng dụng, driver, build, quy ước, tài liệu, lịch sử Git liên quan và ngữ cảnh hội thoại có sẵn. Ghi hướng dẫn AGENTS cùng tám tài liệu `.context/`. Tách yêu cầu menu mới khỏi firmware cũ và các phương án đang đề xuất.
- Phạm vi kiểm chứng là tài liệu và trạng thái repo. Chưa build lại, nạp hoặc đo trên Pico trong phiên này. Cần đo FPS, độ trễ xử lý nút, tràn bộ đệm và hành vi dừng sau triển khai.
- Đồng bộ đa máy cần commit chứa các tài liệu trên nhánh được chia sẻ. Kiểm tra Git thực tế khi mở lại. Xem [bàn giao](HANDOFF.md) và [việc còn lại](TODO.md).
