#ifndef TASK1_H
#define TASK1_H

#include <stdbool.h>
#include <stdint.h>

bool task1_open(void);
void task1_render(void);
int task1_poll(uint64_t now);
bool task1_due(uint64_t now);
void task1_submit(uint64_t now);
bool task1_drain(uint64_t deadline);
void task1_close(void);

#endif
