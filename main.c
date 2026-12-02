// Thông tin
//==============================================================================
// Tệp          : main.c
// Bo mạch      : Raspberry Pi Pico W (RP2040)
// Tác giả      : @Kn45nb
// Công cụ      : Arm GNU Toolchain 15.3.rel2, Ninja 1.13.2, CMake 4.5.1
// SDK          : Pico SDK (pico-sdk-master)
// Mô tả        : Đọc nút nhấn trên core 0 và điều phối tác vụ trên core 1.
//==============================================================================


//Include Lib
//==============================================================================
// Base
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// SDK Pico
#include "pico/critical_section.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "pico/util/queue.h"

// Project libs
#include "task1.h"

// Ngoại vi
#include "hardware/gpio.h"
//==============================================================================


// Defines
//==============================================================================
#define BUTTON_A_GPIO         10u
#define BUTTON_B_GPIO         11u
#define BUTTON_C_GPIO         12u
#define BUTTON_LOCKOUT_US     1000000u  // Khoảng khóa riêng của mỗi nút [µs].
#define BUTTON_POLL_MS        5u        // Chu kỳ đọc nút [ms].
#define TASK_TEXT_BYTES       128u
#define CORE1_QUEUE_DEPTH     1u
//==============================================================================


// Types
//==============================================================================
typedef struct
{
    unsigned int gpio;
    bool         was_pressed;
    uint64_t     accept_after_us;
} button_t;

typedef struct
{
    int  task;
    char text[TASK_TEXT_BYTES];
} core1_job_t;

typedef bool (*core1_task_fn)(const char *text, bool (*cancel_requested)(void));

typedef enum
{
    CORE1_IDLE,
    CORE1_ACTIVE,
    CORE1_STOP_REQUESTED,
} core1_state_t;
//==============================================================================


// Var
//==============================================================================
static int   task                        = 1;            // Mã tác vụ gửi khi nhấn A.
static char  task_text[TASK_TEXT_BYTES]  = "RBP PICOW";  // Chuỗi gửi kèm [128 byte].
//==============================================================================


// Trạng thái Core 1
//==============================================================================
static queue_t             core1_queue;
static critical_section_t  core1_state_lock;
static core1_state_t       core1_state      = CORE1_IDLE;
static bool                core1_launched;  // Chỉ core 0 đọc và ghi.
//==============================================================================


// Functions
//==============================================================================
static void button_init(unsigned int gpio)
{
    gpio_init(gpio);
    gpio_set_dir(gpio, GPIO_IN);
    gpio_pull_up(gpio);
}

static bool button_take_press(button_t *button, uint64_t now_us)
{
    const bool pressed = !gpio_get(button->gpio);
    const bool new_press = pressed && !button->was_pressed;
    button->was_pressed = pressed;

    if (!new_press || now_us < button->accept_after_us)
    {
        return false;
    }

    button->accept_after_us = now_us + BUTTON_LOCKOUT_US;
    return true;
}

static bool core1_cancel_requested(void)
{
    critical_section_enter_blocking(&core1_state_lock);
    const bool requested = core1_state == CORE1_STOP_REQUESTED;
    critical_section_exit(&core1_state_lock);

    return requested;
}

static void core1_mark_idle(void)
{
    critical_section_enter_blocking(&core1_state_lock);
    core1_state = CORE1_IDLE;
    critical_section_exit(&core1_state_lock);
}

static void core1_stop_task(void)
{
    critical_section_enter_blocking(&core1_state_lock);

    if (core1_state == CORE1_ACTIVE)
    {
        core1_state = CORE1_STOP_REQUESTED;
    }

    critical_section_exit(&core1_state_lock);
}

static core1_task_fn core1_select_task(int task_id)
{
    switch (task_id)
    {
        case 1:
            return task1;

        default:
            return NULL;
    }
}

static void core1_entry(void)
{
    for (;;)
    {
        core1_job_t job;
        queue_remove_blocking(&core1_queue, &job);

        const core1_task_fn run = core1_select_task(job.task);

        if (run != NULL)
        {
            while (!core1_cancel_requested())
            {
                // true cho phép chạy lượt tiếp theo. false kết thúc tác vụ.
                if (!run(job.text, core1_cancel_requested))
                {
                    break;
                }
            }
        }

        core1_mark_idle();
    }
}

static bool core1_start_task(int task_id, const char text[TASK_TEXT_BYTES])
{
    critical_section_enter_blocking(&core1_state_lock);

    if (core1_state != CORE1_IDLE)
    {
        critical_section_exit(&core1_state_lock);
        return false;
    }

    core1_state = CORE1_ACTIVE;
    critical_section_exit(&core1_state_lock);

    if (!core1_launched)
    {
        multicore_launch_core1(core1_entry);
        core1_launched = true;
    }

    core1_job_t job = { .task = task_id };

    memcpy(job.text, text, sizeof job.text);
    job.text[sizeof job.text - 1u] = '\0';

    if (!queue_try_add(&core1_queue, &job))
    {
        core1_mark_idle();
        return false;
    }

    return true;
}

int main(void)
{
    // Khai báo trạng thái riêng cho từng nút.
    button_t button_a = { .gpio = BUTTON_A_GPIO };
    button_t button_b = { .gpio = BUTTON_B_GPIO };
    button_t button_c = { .gpio = BUTTON_C_GPIO };

    // Khởi tạo GPIO và điện trở kéo lên nội.
    button_init(button_a.gpio);
    button_init(button_b.gpio);
    button_init(button_c.gpio);

    // Chuẩn bị bộ điều phối trước khi nhận lệnh từ nút A.
    critical_section_init(&core1_state_lock);

    if (!queue_init(&core1_queue, sizeof(core1_job_t), CORE1_QUEUE_DEPTH))
    {
        panic("Could not initialize the core 1 queue");
    }

    for (;;)
    {
        // Dùng cùng một mốc thời gian để đọc cả ba nút.
        const uint64_t now_us = time_us_64();
        const bool a_pressed = button_take_press(&button_a, now_us);
        const bool b_pressed = button_take_press(&button_b, now_us);
        (void)button_take_press(&button_c, now_us);  // Chưa gán chức năng C.

        // Ưu tiên lệnh dừng khi nhận A và B trong cùng một vòng đọc.
        if (b_pressed)
        {
            core1_stop_task();
        }
        else if (a_pressed)
        {
            (void)core1_start_task(task, task_text);
        }

        sleep_ms(BUTTON_POLL_MS);
    }
}
//==============================================================================