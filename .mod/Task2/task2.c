#include "task2.h"

bool task2(const char *text, bool (*cancel_requested)(void))
{
    (void)text;
    // Khung cho Task2. Giữ task trong danh sách cho đến khi có lệnh dừng.
    return !cancel_requested();
}
