#ifndef TASK1_H
#define TASK1_H

#include <stdbool.h>

// Core 1 gọi hàm này cho mỗi lượt. false kết thúc tác vụ hiện tại.
bool task1(const char *text, bool (*cancel_requested)(void));

#endif
