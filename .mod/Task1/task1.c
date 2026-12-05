// Task1 thử nghiệm hai OLED. Core 1 gọi các bước tại ranh giới an toàn.
#include "task1.h"
#include "ssd1308.h"
#include "pico/time.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

//VAR===
static ssd1308_t oled[2] = {
    { .bus = i2c0, .address = 0x3c, .dma_channel = -1 },
    { .bus = i2c1, .address = 0x3c, .dma_channel = -1 }
};
static ssd1308_transfer_t banks[2][2];
static uint8_t pixels[SSD1308_FRAME_BYTES];
static unsigned int write_bank;
static bool in_flight;
static uint64_t epoch, next_frame, submitted_at;

static void line(int x, int y, int end_x, int end_y)
{
    int dx = abs(end_x - x), dy = -abs(end_y - y);
    int sx = x < end_x ? 1 : -1, sy = y < end_y ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pixels[(y / 8) * SSD1308_WIDTH + x] |= 1u << (y % 8);
        if (x == end_x && y == end_y) break;
        int twice = 2 * err;
        if (twice >= dy) { err += dy; x += sx; }
        if (twice <= dx) { err += dx; y += sy; }
    }
}

bool task1_open(void)
{
    write_bank = 0;
    in_flight = false;
    epoch = next_frame = 0;
    return ssd1308_open(&oled[0], 4, 5) && ssd1308_open(&oled[1], 6, 7);
}

void task1_render(void)
{
    const uint64_t elapsed = next_frame - epoch;
    const float angle = (elapsed % 5000000u) * (6.283185307f / 5000000.0f);
    float c = 17 * cosf(angle), s = 17 * sinf(angle);
    int x[4], y[4];
    for (int i = 0; i < 4; ++i) {
        int u = (i == 0 || i == 3) ? -1 : 1;
        int v = i < 2 ? -1 : 1;
        x[i] = lroundf(63.5f + u * c - v * s);
        y[i] = lroundf(31.5f + u * s + v * c);
    }
    memset(pixels, 0, sizeof pixels);
    for (int i = 0; i < 4; ++i)
        line(x[i], y[i], x[(i + 1) % 4], y[(i + 1) % 4]);
    ssd1308_prepare(&banks[write_bank][0], pixels, epoch == 0);
    memset(pixels, 0, sizeof pixels);
    ssd1308_draw_seconds(pixels, elapsed / 1000000u);
    // @Kn45nb#AddLate: đánh giá truyền lại khi bộ đếm chưa đổi.
    ssd1308_prepare(&banks[write_bank][1], pixels, epoch == 0);
}

bool task1_due(uint64_t now)
{
    return !in_flight && now >= next_frame;
}

void task1_submit(uint64_t now)
{
    for (unsigned int i = 0; i < 2; ++i)
        ssd1308_submit(&oled[i], &banks[write_bank][i]);
    in_flight = true;
    submitted_at = now;
    write_bank ^= 1;
    if (epoch == 0) epoch = now;
    // Mốc tuyệt đối đầu tiên sau now, kể cả khi bỏ lỡ một mốc.
    uint64_t index = ((now - epoch + 1) * 30 + 999999) / 1000000;
    next_frame = epoch + index * 1000000 / 30;
}

int task1_poll(uint64_t now)
{
    if (!in_flight) return 1;
    int a = ssd1308_transfer_status(&oled[0]);
    int b = ssd1308_transfer_status(&oled[1]);
    if (a < 0 || b < 0) return -1;
    if (a && b) { in_flight = false; return 1; }
    return now - submitted_at >= 33333 ? -1 : 0;
}

bool task1_drain(uint64_t deadline)
{
    if (!in_flight) return true;
    for (;;) {
        int a = ssd1308_transfer_status(&oled[0]);
        int b = ssd1308_transfer_status(&oled[1]);
        if (a && b) return a > 0 && b > 0;
        if (time_us_64() >= deadline) return false;
        tight_loop_contents();
    }
}

void task1_close(void)
{
    for (unsigned int i = 0; i < 2; ++i) ssd1308_close(&oled[i]);
    in_flight = false;
}
