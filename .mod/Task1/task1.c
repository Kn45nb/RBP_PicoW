// Thông tin
//==============================================================================
// Tệp          : .mod/Task1/task1.c
// Bo mạch      : Raspberry Pi Pico W (RP2040)
// Công cụ      : Arm GNU Toolchain 15.3.rel2, Ninja 1.13.2, CMake 4.5.1
// SDK          : Pico SDK (pico-sdk-master)
// Tác giả      : @Kn45nb
// Mô tả        : Xuất hình lên hai OLED từ core 1 qua I²C và DMA.
//==============================================================================


// Thư viện
//==============================================================================
#include <stdbool.h>
#include "pico/stdlib.h"
#include "task1.h"
#include "ssd1308.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
//==============================================================================


// Định nghĩa
//==============================================================================
#define OLED_I2C_BAUD_HZ        100000u  // Tốc độ mỗi bus I²C [Hz].
#define OLED_POWER_WAIT_MS      100u     // Thời gian chờ ở lần chạy đầu [ms].

#define OLED_1_I2C              i2c0
#define OLED_1_SDA_GPIO         4u
#define OLED_1_SCL_GPIO         5u
#define OLED_1_ADDRESS          0x3Cu    // Địa chỉ I²C 7 bit của OLED 1.

#define OLED_2_I2C              i2c1
#define OLED_2_SDA_GPIO         6u
#define OLED_2_SCL_GPIO         7u
#define OLED_2_ADDRESS          0x3Cu    // Có thể trùng địa chỉ vì khác bus.
//==============================================================================


// Biến
//==============================================================================
static int dma_channel = -1;     // Core 1 giữ kênh DMA từ lần chạy đầu.

// Kết quả tác vụ gần nhất của từng OLED, dùng để xem qua debugger.
static volatile bool oled_1_ok;
static volatile bool oled_2_ok;
//==============================================================================


// Hàm
//==============================================================================
// Đặt tốc độ bus và nối các chân đã chọn với bộ I²C phần cứng.
static void oled_bus_init(i2c_inst_t *bus,
                          unsigned int sda_gpio,
                          unsigned int scl_gpio)
{
    i2c_init(bus, OLED_I2C_BAUD_HZ);
    gpio_set_function(sda_gpio, GPIO_FUNC_I2C);
    gpio_set_function(scl_gpio, GPIO_FUNC_I2C);
}

void task1(uint8_t digit_1, uint8_t digit_2)
{
    if (dma_channel < 0)
    {
        // Giữ một kênh DMA cho cả hai OLED và chờ nguồn ổn định.
        dma_channel = dma_claim_unused_channel(true);
        sleep_ms(OLED_POWER_WAIT_MS);
    }

    const ssd1308_t oled_1 = {
        .bus         = OLED_1_I2C,
        .address     = OLED_1_ADDRESS,
        .dma_channel = dma_channel,
    };
    const ssd1308_t oled_2 = {
        .bus         = OLED_2_I2C,
        .address     = OLED_2_ADDRESS,
        .dma_channel = dma_channel,
    };

    // Khởi tạo lại hai bộ I²C trước mỗi lệnh xuất hình.
    oled_bus_init(oled_1.bus, OLED_1_SDA_GPIO, OLED_1_SCL_GPIO);
    oled_bus_init(oled_2.bus, OLED_2_SDA_GPIO, OLED_2_SCL_GPIO);

    // Mỗi OLED chỉ nhận ảnh nếu bước khởi tạo của chính nó thành công.
    // Hai OLED dùng DMA lần lượt. Lỗi ở OLED 1 vẫn cho phép thử OLED 2.
    oled_1_ok = ssd1308_init(&oled_1) &&
                ssd1308_show_digit(&oled_1, digit_1);

    oled_2_ok = ssd1308_init(&oled_2) &&
                ssd1308_show_digit(&oled_2, digit_2);
}
//==============================================================================