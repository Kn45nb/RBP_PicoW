// Thông tin
//==============================================================================
// Tệp          : .lib/SSD1308/ssd1308.c
// Bo mạch      : Raspberry Pi Pico W (RP2040)
// Công cụ      : Arm GNU Toolchain 15.3.rel2, Ninja 1.13.2, CMake 4.5.1
// SDK          : Pico SDK (pico-sdk-master)
// Tác giả      : @Kn45nb
// Mô tả        : Khởi tạo SSD1308 và truyền ảnh qua I²C bằng DMA.
//==============================================================================


// Thư viện
//==============================================================================
#include <stddef.h>
#include <string.h>

#include "pico/time.h"
#include "hardware/dma.h"

#include "ssd1308.h"
//==============================================================================


// Định nghĩa
//==============================================================================
#define OLED_WIDTH              SSD1308_WIDTH
#define OLED_HEIGHT             SSD1308_HEIGHT
#define OLED_PAGE_HEIGHT        SSD1308_PAGE_HEIGHT
#define OLED_PAGE_COUNT         (OLED_HEIGHT / OLED_PAGE_HEIGHT)
#define OLED_COMMAND_CONTROL    0x00u   // Byte điều khiển cho gói lệnh.
#define OLED_DATA_CONTROL       0x40u   // Byte điều khiển cho gói dữ liệu ảnh.
#define OLED_I2C_TIMEOUT_US     30000u  // Thời hạn mỗi lần ghi I²C [µs].

#define DIGIT_COUNT             10u
#define DIGIT_WIDTH             5u
#define DIGIT_HEIGHT            7u
#define DIGIT_SCALE             8u
#define DIGIT_LEFT              ((OLED_WIDTH - DIGIT_WIDTH * DIGIT_SCALE) / 2u)
#define DIGIT_TOP               ((OLED_HEIGHT - DIGIT_HEIGHT * DIGIT_SCALE) / 2u)
//==============================================================================


// Biến
//==============================================================================
// Mỗi phần tử là một cột của chữ số 5 × 7. Bit 0 là pixel trên cùng.
static const uint8_t digit_font[DIGIT_COUNT][DIGIT_WIDTH] = {
    { 0x3E, 0x51, 0x49, 0x45, 0x3E }, // 0
    { 0x00, 0x42, 0x7F, 0x40, 0x00 }, // 1
    { 0x42, 0x61, 0x51, 0x49, 0x46 }, // 2
    { 0x21, 0x41, 0x45, 0x4B, 0x31 }, // 3
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, // 4
    { 0x27, 0x45, 0x45, 0x45, 0x39 }, // 5
    { 0x3C, 0x4A, 0x49, 0x49, 0x30 }, // 6
    { 0x01, 0x71, 0x09, 0x05, 0x03 }, // 7
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, // 8
    { 0x06, 0x49, 0x49, 0x29, 0x1E }, // 9
};
//==============================================================================


// Hàm
//==============================================================================
static bool oled_write(const ssd1308_t *display,
                       const uint8_t *packet,
                       size_t length)
{
    // Mỗi phần tử 16 bit chứa byte dữ liệu và bit STOP của bộ I²C.
    uint16_t commands[1u + OLED_WIDTH];

    if (length == 0u || length > sizeof commands / sizeof commands[0])
    {
        return false;
    }

    for (size_t index = 0; index < length; ++index)
    {
        commands[index] = packet[index];
    }

    commands[length - 1u] |= I2C_IC_DATA_CMD_STOP_BITS;

    i2c_hw_t *const hw = i2c_get_hw(display->bus);
    const unsigned int channel = (unsigned int)display->dma_channel;
    const absolute_time_t deadline = make_timeout_time_us(OLED_I2C_TIMEOUT_US);

    // Chờ bộ I²C tắt trước khi thay địa chỉ thiết bị đích.
    hw->enable = 0u;
    while ((hw->enable_status & I2C_IC_ENABLE_STATUS_IC_EN_BITS) != 0u)
    {
        if (time_reached(deadline))
        {
            return false;
        }
        tight_loop_contents();
    }

    hw->tar = display->address;
    (void)hw->clr_tx_abrt;
    (void)hw->clr_stop_det;
    hw->enable = I2C_IC_ENABLE_ENABLE_BITS;

    // DMA đọc tuần tự từ mảng và ghi vào thanh ghi DATA_CMD theo nhịp DREQ.
    dma_channel_config config = dma_channel_get_default_config(channel);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, i2c_get_dreq(display->bus, true));

    dma_channel_configure(channel, &config, &hw->data_cmd,
                          commands, (uint32_t)length, true);

    for (;;)
    {
        const uint32_t status = hw->raw_intr_stat;

        if ((status & I2C_IC_RAW_INTR_STAT_TX_ABRT_BITS) != 0u ||
            time_reached(deadline))
        {
            // Dừng DMA trước khi thoát vì commands là vùng đệm cục bộ.
            dma_channel_abort(channel);
            (void)hw->clr_tx_abrt;
            (void)hw->clr_stop_det;
            hw->enable = 0u;
            return false;
        }

        // Chờ cả DMA ghi xong FIFO và bộ I²C phát điều kiện STOP.
        if ((status & I2C_IC_RAW_INTR_STAT_STOP_DET_BITS) != 0u &&
            !dma_channel_is_busy(channel))
        {
            (void)hw->clr_stop_det;
            return true;
        }

        tight_loop_contents();
    }
}

bool ssd1308_init(const ssd1308_t *display)
{
    static const uint8_t commands[] = {
        OLED_COMMAND_CONTROL,
        0xAE,                    // Tắt màn hình.
        0xD5, 0x80,              // Đặt xung nhịp hiển thị.
        0xA8, OLED_HEIGHT - 1u,  // Đặt tỷ lệ quét cho 64 hàng.
        0xD3, 0x00,              // Đặt độ lệch hiển thị về 0.
        0x40,                    // Bắt đầu hiển thị từ hàng 0.
        0x8D, 0x14,              // Bật mạch bơm điện tích nội.
        0x20, 0x02,              // Chọn chế độ địa chỉ theo trang.
        0xA1,                    // Đảo ánh xạ các cột SEG.
        0xC8,                    // Đảo hướng quét các hàng COM.
        0xDA, 0x12,              // Cấu hình chân COM cho 64 hàng.
        0x81, 0x7F,              // Đặt độ tương phản.
        0xD9, 0xF1,              // Đặt thời gian nạp trước.
        0xDB, 0x40,              // Đặt mức điện áp VCOMH.
        0xA4,                    // Hiển thị nội dung từ RAM.
        0xA6,                    // Hiển thị theo cực tính bình thường.
        0x2E,                    // Tắt cuộn màn hình.
    };

    return oled_write(display, commands, sizeof commands);
}

bool ssd1308_show_digit(const ssd1308_t *display, uint8_t digit)
{
    static const uint8_t display_on[] = { OLED_COMMAND_CONTROL, 0xAF };

    if (digit >= DIGIT_COUNT)
    {
        return false;
    }

    for (unsigned int page = 0; page < OLED_PAGE_COUNT; ++page)
    {
        const uint8_t set_page[] = {
            OLED_COMMAND_CONTROL,
            (uint8_t)(0xB0u + page),
            0x00,                // Bốn bit thấp của địa chỉ cột.
            0x10,                // Bốn bit cao của địa chỉ cột.
        };
        uint8_t data[1u + OLED_WIDTH] = { OLED_DATA_CONTROL };

        for (unsigned int column = 0; column < DIGIT_WIDTH; ++column)
        {
            const uint8_t glyph_column = digit_font[digit][column];
            uint8_t pixels = 0u;

            for (unsigned int bit = 0; bit < OLED_PAGE_HEIGHT; ++bit)
            {
                const unsigned int y = page * OLED_PAGE_HEIGHT + bit;

                if (y >= DIGIT_TOP && y < DIGIT_TOP + DIGIT_HEIGHT * DIGIT_SCALE)
                {
                    const unsigned int row = (y - DIGIT_TOP) / DIGIT_SCALE;

                    if ((glyph_column & (1u << row)) != 0u)
                    {
                        pixels |= (uint8_t)(1u << bit);
                    }
                }
            }

            // Lặp cột ảnh để phóng chữ số theo chiều ngang.
            for (unsigned int dx = 0; dx < DIGIT_SCALE; ++dx)
            {
                const unsigned int x = DIGIT_LEFT + column * DIGIT_SCALE + dx;
                data[1u + x] = pixels;
            }
        }

        if (!oled_write(display, set_page, sizeof set_page) ||
            !oled_write(display, data, sizeof data))
        {
            return false;
        }
    }

    return oled_write(display, display_on, sizeof display_on);
}

bool ssd1308_show_frame(const ssd1308_t *display,
                        const uint8_t *frame,
                        size_t frame_size)
{
    static const uint8_t display_on[] = { OLED_COMMAND_CONTROL, 0xAF };

    if (frame == NULL || frame_size != SSD1308_FRAME_BYTES)
    {
        return false;
    }

    uint8_t data[1u + OLED_WIDTH] = { OLED_DATA_CONTROL };

    for (unsigned int page = 0; page < OLED_PAGE_COUNT; ++page)
    {
        const uint8_t set_page[] = {
            OLED_COMMAND_CONTROL,
            (uint8_t)(0xB0u + page),
            0x00u,               // Bốn bit thấp của địa chỉ cột.
            0x10u,               // Bốn bit cao của địa chỉ cột.
        };

        // Byte đầu điều khiển gói dữ liệu. Phần còn lại là ảnh của một trang.
        memcpy(data + 1u, frame + page * OLED_WIDTH, OLED_WIDTH);

        if (!oled_write(display, set_page, sizeof set_page) ||
            !oled_write(display, data, sizeof data))
        {
            return false;
        }
    }

    return oled_write(display, display_on, sizeof display_on);
}
//==============================================================================