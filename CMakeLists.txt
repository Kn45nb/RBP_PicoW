cmake_minimum_required(VERSION 3.13)

# Chọn bo Pico W và lấy Pico SDK từ thư mục cục bộ của dự án.
set(PICO_BOARD pico_w)
include("${CMAKE_CURRENT_LIST_DIR}/pico-sdk-master/pico_sdk_init.cmake")

project(main C CXX ASM)
pico_sdk_init()

# Tạo target firmware và bổ sung mã nguồn của tác vụ OLED cùng driver.
add_executable(main main.c)

target_sources(main PRIVATE
    .mod/Task1/task1.c
    .lib/SSD1308/ssd1308.c
)

# Thêm đường dẫn để trình biên dịch tìm thấy task1.h và ssd1308.h.
target_include_directories(main PRIVATE
    .mod/Task1
    .lib/SSD1308
)

# Liên kết hỗ trợ hai core, hàng đợi liên lõi, I²C và DMA.
target_link_libraries(main PRIVATE
    pico_stdlib
    pico_multicore
    pico_util
    hardware_i2c
    hardware_dma
)

pico_add_extra_outputs(main)