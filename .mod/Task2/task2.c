#include "task2.h"
#include "pico/time.h"

//VAR===
static absolute_time_t end_time;

void task2_start(void)
{
    end_time = make_timeout_time_ms(1000);
}

bool task2_finished(bool stop_requested)
{
    // Chưa ghi bộ nhớ. Mọi lượt kiểm tra hiện là điểm dừng an toàn.
    return stop_requested || time_reached(end_time);
}
