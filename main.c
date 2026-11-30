// Thông tin
//==============================================================================
// Tệp          : main.c
// Bo mạch      : Raspberry Pi Pico W (RP2040)
// Công cụ      : Arm GNU Toolchain 15.3.rel2, Ninja 1.13.2, CMake 4.5.1
// SDK          : Pico SDK (pico-sdk-master)
// Tác giả      : @Kn45nb
// Mô tả        : Core 0 chọn tác vụ và gửi lệnh cho core 1 qua hàng đợi.
//==============================================================================


// Thư viện
//==============================================================================
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "task1.h"
//==============================================================================


// Định nghĩa
//==============================================================================
#define CORE1_QUEUE_DEPTH       4u  // Số lệnh có thể chờ trong hàng đợi.
//==============================================================================


// Kiểu dữ liệu
//==============================================================================
// Chữ ký chung của các tác vụ mà core 0 có thể giao cho core 1.
typedef void (*core1_task_fn)(uint8_t arg_1, uint8_t arg_2);

typedef struct
{
    core1_task_fn run;    // Hàm do core 0 chọn.
    uint8_t       arg_1;  // Tham số thứ nhất.
    uint8_t       arg_2;  // Tham số thứ hai.
} core1_job_t;
//==============================================================================


// Biến
//==============================================================================
static queue_t core1_queue;
//==============================================================================


// Hàm
//==============================================================================
// Core 0 gửi hàm và tham số. Hàng đợi sao chép lệnh trước khi hàm trả về.
// true nghĩa là đã xếp lệnh. false nghĩa là thiếu hàm hoặc hàng đợi đã đầy.
static bool core1_submit(core1_task_fn run, uint8_t arg_1, uint8_t arg_2)
{
    if (run == NULL)
    {
        return false;
    }

    const core1_job_t job = {
        .run   = run,
        .arg_1 = arg_1,
        .arg_2 = arg_2,
    };

    return queue_try_add(&core1_queue, &job);
}

// Core 1 chờ lệnh và chạy từng hàm theo thứ tự đã nhận.
static void core1_entry(void)
{
    for (;;)
    {
        core1_job_t job;

        queue_remove_blocking(&core1_queue, &job);
        job.run(job.arg_1, job.arg_2);
    }
}

int main(void)
{
    // Tạo hàng đợi trước khi cho core 1 bắt đầu sử dụng.
    if (!queue_init(&core1_queue, sizeof(core1_job_t), CORE1_QUEUE_DEPTH))
    {
        panic("Could not initialize the core 1 queue");
    }

    multicore_launch_core1(core1_entry);

    // Core 0 chọn Task1 và giao hiển thị số 1 trên OLED 1, số 2 trên OLED 2.
    if (!core1_submit(task1, 1u, 2u))
    {
        panic("Could not submit the startup OLED job");
    }

    for (;;)
    {
        // Đặt logic chọn tác vụ và gửi các lệnh tiếp theo của core 0 tại đây.
        sleep_ms(1000u);
    }
}
//==============================================================================