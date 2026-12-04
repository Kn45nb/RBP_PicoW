#ifndef TASK2_H
#define TASK2_H

#include <stdbool.h>

// Core 1 gọi hàm này cho mỗi lượt. false kết thúc tác vụ hiện tại.
bool task2(const char *text, bool (*cancel_requested)(void));

#endif
