// Thông tin
//==============================================================================
// Tệp          : .mod/Task1/task1.c
// Tác giả      : @Kn45nb
// Mô tả        : Tác vụ thử 1.000 ms, có thể dừng trong lúc chờ.
//==============================================================================

#include "task1.h"

#include "pico/time.h"

#define TASK1_TEST_DELAY_MS   1000u
#define TASK1_CANCEL_POLL_MS  10u

// Quan sát qua debugger để kiểm tra dữ liệu và số lượt chạy thành công.
static volatile char task1_first_char;
static volatile unsigned int task1_completed_runs;

bool task1(const char *text, bool (*cancel_requested)(void))
{
    task1_first_char = text[0];
    const absolute_time_t deadline = make_timeout_time_ms(TASK1_TEST_DELAY_MS);

    while (!time_reached(deadline))
    {
        if (cancel_requested())
        {
            return false;
        }

        sleep_ms(TASK1_CANCEL_POLL_MS);
    }

    if (cancel_requested())
    {
        return false;
    }

    ++task1_completed_runs;
    return true;
}
