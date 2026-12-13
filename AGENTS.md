# Bộ nhớ dùng chung của RBP_PicoW

Cập nhật 2026-12-13 22:55 +07:00 · Device `KN45N-RC14-UD`

## Trước khi làm việc

1. Đọc [HANDOFF](.context/HANDOFF.md), [PROJECT](.context/PROJECT.md), [MEMORY](.context/MEMORY.md), [CONVENTIONS](.context/CONVENTIONS.md), [DEVICES](.context/DEVICES.md), [DECISIONS](.context/DECISIONS.md), [PROGRESS](.context/PROGRESS.md) và [TODO](.context/TODO.md) trước khi bắt đầu. Nếu thiếu tệp, kiểm tra nhánh và lịch sử trước khi tạo lại.
2. Xác định Device theo tên máy, thư mục gốc và bảng DEVICES. Ghi tên máy quan sát được nếu bí danh chưa xác nhận. Ưu tiên đường dẫn tương đối từ gốc checkout. Chỉ thao tác trong dự án.
3. Kiểm tra `git status --short --branch`, `git log -1 --oneline` và thay đổi cục bộ. Đọc mã liên quan để đối chiếu với tài liệu. Các tham chiếu `origin/*` cục bộ có thể cũ. Tôn trọng công việc dở dang của người dùng và các Device khác.
4. Tuân thủ chỉ dẫn mới nhất của người dùng, quy ước bên dưới và CONVENTIONS. Với thiết kế mới, thảo luận → kết luận → viết code, chờ xác nhận khi chuyển bước. Với thông số menu Core 0 dùng `// Hằng/Biến` theo yêu cầu riêng mới hơn quy tắc 3. Giữ quy tắc gốc cho các phần khác.

## Khi ghi và bàn giao

- Đọc lại từng tệp ngay trước khi ghi, so với bản đã đọc lúc bắt đầu, chỉ sửa phần cần thiết. Nếu có thay đổi đồng thời, đối chiếu Git và nội dung trên đĩa. Khi xung đột, giữ cả hai phiên bản kèm nguồn, Device và mốc thời gian nếu biết, ghi điểm bất đồng vào HANDOFF. Tránh ghi đè, tự chọn một phía, reset hay ép đẩy.
- Khi có thông tin quan trọng, cập nhật tệp tương ứng trong `.context/`. Sau mỗi nhiệm vụ làm thay đổi trạng thái, cập nhật cả PROGRESS, TODO và HANDOFF, kể cả khi chỉ thay đổi quyết định. Ghi thời gian ISO có múi giờ và Device thực hiện trên từng tệp cập nhật. Ghi rõ kết quả kiểm tra, giả định và việc còn mở.
- Kiểm tra chéo liên kết, thông số, trạng thái Git và phạm vi diff. Đồng bộ qua commit trên cùng nhánh GitHub theo quyền người dùng đã cấp. Thay đổi chỉ có trong checkout sẽ chưa đến máy khác.
- Giữ nguyên chỉ dẫn và lịch sử hữu ích. Tuyệt đối tránh lưu mật khẩu, token, API key, thông tin xác thực hoặc log chứa bí mật.


# Quy ước trình bày C của Kn45nb

Áp dụng khi tạo hoặc chỉnh sửa mã C do Kn45nb phát triển. Trong dự án RBP_PicoW, phạm vi là `main.c` và các tệp `.c`, `.h` thuộc `.mod/`, `.lib/`. Ví dụ bên dưới lấy từ firmware Pico W. Khi áp dụng cho dự án khác, dùng thông tin và tên chức năng thực tế của dự án đó.

## 1. Mở đầu mỗi tệp bằng khối `// Infomation`

Dòng đầu của cả tệp nguồn và tệp tiêu đề là `// Infomation`. Giữ nguyên cách viết này. Trong tệp `.h`, đặt khối thông tin trước `#ifndef` của include guard. Ghi đủ sáu trường theo thứ tự trong ví dụ. Trường **Tệp** dùng đường dẫn tương đối từ gốc dự án. Trường **Mô tả** nêu nhiệm vụ cụ thể của tệp. Lấy thông tin bo mạch, công cụ, SDK và tác giả từ dự án. Nếu một trường chưa có dữ liệu, ghi “Chưa xác định”.

```c
// Infomation
//==============================================================================
// Tệp          : .mod/Task2/task2.c
// Bo mạch      : Raspberry Pi Pico W (RP2040)
// Công cụ      : Arm GNU Toolchain 15.3.rel2, Ninja 1.13.2, CMake 4.5.1
// SDK          : Pico SDK (pico-sdk-master)
// Tác giả      : @Kn45nb
// Mô tả        : Chạy tác vụ thử thời gian 1000 ms và xử lý yêu cầu dừng.
//==============================================================================
```

## 2. Đặt tên tiếng Việt cho từng khối chức năng

Một khối có thể chứa nhiều khai báo hoặc hàm cùng nhiệm vụ. Đặt tiêu đề ở cấp tệp, theo dạng `// Tên khối`. Chọn tên mô tả được phần mã ngay bên dưới, chẳng hạn `// Thư viện`, `// Kiểu dữ liệu của nút nhấn` hoặc `// Dừng Task1 và thu hồi DMA`.

```c
// Khai báo hàm vòng đời Task1
//==============================================================================
static void start(void *state);
static bool run_step(void *state);
static void begin_stop(void *state);
static task_stop_result_t stop_step(void *state);
//==============================================================================
```

## 3. Gom biến và hằng cấp tệp vào `// Biến/Hằng`

Dùng đúng tiêu đề `// Biến/Hằng` cho biến trạng thái, macro định nghĩa hằng, mảng tra cứu, bảng hàm và đối tượng `const` ở cấp tệp. Trong tệp `.h`, các khai báo `extern` của những đối tượng này cũng thuộc khối đó. Đặt kiểu dữ liệu cần dùng trước khối. Biến tạm chỉ phục vụ một lần gọi hàm được khai báo ngay trong hàm sử dụng.

```c
// Biến/Hằng
//==============================================================================
#define POLL_US 1000u

static button_t buttons[] = { { .gpio = 10 }, { .gpio = 11 }, { .gpio = 12 } };
static bool led_on;
//==============================================================================
```

Ví dụ về biến tạm trong thân hàm:

```c
uint64_t now = time_us_64();
read_commands(now);
```

## 4. Mỗi khối có một dòng mở và một dòng kết giống nhau

Dùng chính xác dòng phân cách trong ví dụ, gồm `//` liền với 78 dấu `=`. Đặt dòng mở ngay dưới tiêu đề và dòng kết ngay sau nội dung cuối cùng của khối. Quy tắc này áp dụng cả cho khối cuối tệp.

```c
// Thư viện
//==============================================================================
#include "task.h"
#include "pico/time.h"
//==============================================================================
```

## 5. Chừa đúng ba dòng trống giữa hai khối

Đếm từ sau dòng phân cách kết thúc khối trước đến trước tiêu đề khối kế tiếp. Cả ba dòng đều để trống hoàn toàn. Ví dụ dưới đây thể hiện khoảng cách thực tế.

```c
// Thư viện
//==============================================================================
#include <stdint.h>
//==============================================================================



// Biến/Hằng
//==============================================================================
static uint32_t completed_frames;
//==============================================================================
```

## 6. Đặt dấu ngoặc mở khối và `else` trên dòng riêng

Với định nghĩa hàm, `struct`, `enum` và các khối lệnh như `if`, `for`, `while`, `switch`, xuống dòng trước `{`. Căn `{` và `}` thẳng hàng với dòng mở khối. Với chuỗi điều kiện, viết `else` hoặc `else if (...)` trên dòng ngay sau `}`. Mẫu này áp dụng cho khối lệnh và khai báo kiểu. Cú pháp khởi tạo dữ liệu được minh họa ở quy tắc 3.

```c
if (stop_requested)
{
    task_request_stop();
}
else
{
    task_scheduler_step();
}
```

## 7. Xuống dòng và thụt bốn khoảng trắng cho thân một câu lệnh

Khi `if`, `for` hoặc `while` có thân một câu lệnh và đã lược ngoặc, đặt câu lệnh đó trên dòng kế tiếp, thụt thêm bốn khoảng trắng so với từ khóa. Trong ví dụ, `for` có thân nhiều câu lệnh nên dùng ngoặc. Thân của `while` chỉ có `sleep_us(50);`.

```c
for (;;)
{
    sem_acquire_blocking(&wake);
    while (task_scheduler_step())
        sleep_us(50);
}
```
