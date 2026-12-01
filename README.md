# RBP_PicoW

Firmware C cho Raspberry Pi Pico W (RP2040), sử dụng Pico SDK. Nhánh `2OLED`
điều khiển hai màn hình OLED SSD1308 128 × 64 qua hai bus I²C độc lập.

## Cách firmware hoạt động

- **Core 0** chọn tác vụ và gửi hàm cùng tham số qua hàng đợi. Lệnh ban đầu là
  `core1_submit(task1, 1u, 2u)`.
- **Core 1** nhận lệnh và chạy `task1()`. Tác vụ cấu hình hai bus I²C, dựng ảnh
  chữ số và dùng DMA để ghi lệnh cùng dữ liệu ảnh vào FIFO I²C.
- Hai OLED dùng chung một kênh DMA theo lượt. Có thể xem `oled_1_ok` và
  `oled_2_ok` trong debugger để kiểm tra kết quả của lần xuất hình gần nhất.

## Kết nối phần cứng

| Màn hình | Bus | SDA | SCL | Địa chỉ I²C 7 bit | Kết quả dự kiến |
| --- | --- | --- | --- | --- | --- |
| OLED 1 | `i2c0` | GP4, chân 6 | GP5, chân 7 | `0x3C` | Số `1` |
| OLED 2 | `i2c1` | GP6, chân 9 | GP7, chân 10 | `0x3C` | Số `2` |

Nối GND chung giữa Pico W và hai module. Mỗi bus chạy ở 100 kHz và cần điện
trở kéo lên 3,3 V trên cả SDA và SCL. Có thể dùng điện trở kéo sẵn trên module
nếu chúng đã được nối về 3,3 V.

Hai OLED có thể dùng cùng địa chỉ vì nằm trên hai bus riêng. Nếu địa chỉ thực
tế của một module khác `0x3C`, sửa `OLED_1_ADDRESS` hoặc `OLED_2_ADDRESS`
tương ứng trong `.mod/Task1/task1.c`.

## Cấu trúc dự án

```text
RBP_PicoW/
├── main.c
├── CMakeLists.txt
├── build-offline.cmd
├── README.md
├── LICENSE
├── .mod/
│   └── Task1/
│       ├── task1.c
│       └── task1.h
├── .lib/
│   └── SSD1308/
│       ├── ssd1308.c
│       └── ssd1308.h
└── pico-sdk-master/
```

## Build offline trên Windows x64

Đặt `pico-sdk-master/` cạnh `CMakeLists.txt` và chuẩn bị bộ công cụ sau.

| Công cụ | Đường dẫn từ thư mục gốc |
| --- | --- |
| CMake 4.5.1 | `.tool/cmake 4.5.1/bin/cmake.exe` |
| Ninja 1.13.2 | `.tool/ninja v1.13.2/ninja.exe` |
| Arm GNU Toolchain 15.3.rel2 | `.tool/arm-gnu 15.3.rel2/bin/arm-none-eabi-gcc.exe` |
| picotool 2.3.1 | `.tool/picotool/picotool.exe` |
| Python 3 | Trong `PATH` hoặc tại `.tool/python/python.exe` |

Khi chuyển sang máy mới, chép riêng `.tool/` vì thư mục này bị Git bỏ qua.
Chép nguyên thư mục CMake và Arm GNU Toolchain để giữ các thành phần đi kèm.
Để script tạo mới `build-offline/` vì cache CMake chứa đường dẫn của máy cũ.

Mở PowerShell tại thư mục gốc và chạy:

```powershell
# Kiểm tra biên dịch và liên kết, tạo build-offline\main.elf
.\build-offline.cmd check

# Build và xuất build-offline\main.uf2
.\build-offline.cmd
```

Chế độ `check` chạy được khi chưa có `picotool.exe`. Nếu đã có `main.uf2` từ
lần trước, tệp đó chỉ được cập nhật khi chạy lệnh xuất UF2 thành công.

Với SDK cục bộ, CMake có thể báo thiếu TinyUSB, BTstack, CYW43 và lwIP. Các
thành phần đó phục vụ USB của ứng dụng, Bluetooth và mạng. Tác vụ OLED hiện
dùng I²C, DMA và hai core.

### IntelliSense trong VS Code

Trong extension C/C++, đặt **Compile Commands** thành:

```text
${workspaceFolder}/build-offline/compile_commands.json
```

`build-offline.cmd` tạo tệp này trong bước cấu hình CMake.

## Nạp và kiểm tra

1. Giữ nút **BOOTSEL** khi cắm Pico W vào máy tính qua USB.
2. Chép `build-offline\main.uf2` vào ổ `RPI-RP2`.
3. Sau khi bo khởi động lại, kiểm tra OLED 1 hiển thị `1` và OLED 2 hiển thị `2`.

Nếu một màn hình trống, kiểm tra nguồn, GND, SDA/SCL, điện trở kéo lên và địa
chỉ I²C của module đó.

## Giấy phép

Mã do Kn45nb phát hành theo [RBP_PicoW Noncommercial License 1.0](LICENSE)
được sử dụng miễn phí cho mục đích phi thương mại. Khi chia sẻ mã, bản sửa đổi
hoặc firmware có chứa mã thuộc giấy phép này, hãy kèm toàn văn `LICENSE`,
giữ thông báo bản quyền và ghi rõ phần đã sửa đổi.

Cần mua giấy phép riêng trước khi sử dụng vào mục đích thương mại theo mục 3
của `LICENSE`. [Liên hệ Kn45nb](https://github.com/Kn45nb)

Pico SDK đi kèm áp dụng [giấy phép BSD 3-Clause](pico-sdk-master/LICENSE.TXT).
Các thành phần bên thứ ba áp dụng giấy phép riêng của từng thành phần.
