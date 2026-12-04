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
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// SDK Pico
#include "pico/critical_section.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "pico/sem.h"

// Project libs
#include "task1.h"
#include "task2.h"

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
#define CORE1_MAX_TASKS       2u
#define CORE1_CYCLE_PAUSE_MS  1u
//==============================================================================


// Types
//==============================================================================
typedef struct
{
    unsigned int gpio;
    bool         was_pressed;
    uint64_t     accept_after_us;
} button_t;

typedef bool (*core1_task_fn)(const char *text, bool (*cancel_requested)(void));

typedef struct
{
    core1_task_fn run;
    char text[TASK_TEXT_BYTES];
} core1_job_t;
//==============================================================================


// Var
//==============================================================================
// Trạng thái các nút do Core 0 quản lý.
static button_t button_a = { .gpio = BUTTON_A_GPIO };
static button_t button_b = { .gpio = BUTTON_B_GPIO };
static button_t button_c = { .gpio = BUTTON_C_GPIO };

static char task_text[TASK_TEXT_BYTES] = "RBP PICOW";  // Dữ liệu gửi kèm task.

// Trạng thái Core 1
static critical_section_t core1_schedule_lock;
static semaphore_t core1_work_ready;
static core1_job_t core1_jobs[CORE1_MAX_TASKS];
static size_t core1_job_count;
static uint32_t core1_stop_generation;
static uint32_t core1_cycle_generation;  // Chỉ Core 1 đọc và ghi.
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
    critical_section_enter_blocking(&core1_schedule_lock);
    const bool requested = core1_cycle_generation != core1_stop_generation;
    critical_section_exit(&core1_schedule_lock);

    return requested;
}

static void core1_stop_all_tasks(void)
{
    critical_section_enter_blocking(&core1_schedule_lock);
    core1_job_count = 0u;
    // Hủy cả chu kỳ cũ dù Core 0 đã nhận lệnh mới sau nút C.
    ++core1_stop_generation;
    critical_section_exit(&core1_schedule_lock);
}

static void core1_remove_finished_task(core1_task_fn run)
{
    critical_section_enter_blocking(&core1_schedule_lock);
    if (core1_cycle_generation == core1_stop_generation)
    {
        for (size_t index = 0; index < core1_job_count; ++index)
        {
            if (core1_jobs[index].run == run)
            {
                --core1_job_count;
                if (index < core1_job_count)
                {
                    core1_jobs[index] = core1_jobs[index + 1u];
                }
                break;
            }
        }
    }
    critical_section_exit(&core1_schedule_lock);
}

static void core1_start_tasks(bool start_task1, bool start_task2)
{
    const core1_task_fn requested[CORE1_MAX_TASKS] = {
        start_task1 ? task1 : NULL,
        start_task2 ? task2 : NULL,
    };
    bool added = false;

    critical_section_enter_blocking(&core1_schedule_lock);
    for (size_t index = 0; index < CORE1_MAX_TASKS; ++index)
    {
        const core1_task_fn run = requested[index];
        if (run == NULL || core1_job_count == CORE1_MAX_TASKS ||
            (core1_job_count == 1u && core1_jobs[0].run == run))
        {
            continue;
        }

        core1_job_t *const job = &core1_jobs[core1_job_count++];
        job->run = run;
        memcpy(job->text, task_text, sizeof job->text);
        job->text[sizeof job->text - 1u] = '\0';
        added = true;
    }
    critical_section_exit(&core1_schedule_lock);

    if (added)
    {
        (void)sem_release(&core1_work_ready);
    }
}

static void core1_entry(void)
{
    for (;;)
    {
        // Chốt danh sách đầu chu kỳ. Lệnh mới được chạy từ chu kỳ kế.
        core1_job_t cycle[CORE1_MAX_TASKS];
        critical_section_enter_blocking(&core1_schedule_lock);
        const size_t count = core1_job_count;
        core1_cycle_generation = core1_stop_generation;
        memcpy(cycle, core1_jobs, count * sizeof cycle[0]);
        critical_section_exit(&core1_schedule_lock);

        if (count == 0u)
        {
            sem_acquire_blocking(&core1_work_ready);
            continue;
        }

        for (size_t index = 0; index < count; ++index)
        {
            if (core1_cancel_requested())
            {
                break;
            }
            const core1_job_t *const job = &cycle[index];
            if (!job->run(job->text, core1_cancel_requested))
            {
                core1_remove_finished_task(job->run);
            }
        }
        sleep_ms(CORE1_CYCLE_PAUSE_MS);
    }
}

int main(void)
{
    // Khởi tạo GPIO và điện trở kéo lên nội.
    button_init(button_a.gpio);
    button_init(button_b.gpio);
    button_init(button_c.gpio);

    // Core 1 chờ tín hiệu khi danh sách task đang trống.
    critical_section_init(&core1_schedule_lock);
    sem_init(&core1_work_ready, 0, 1);
    multicore_launch_core1(core1_entry);

    for (;;)
    {
        // Dùng cùng một mốc thời gian để đọc cả ba nút.
        const uint64_t now_us = time_us_64();
        const bool a_pressed = button_take_press(&button_a, now_us);
        const bool b_pressed = button_take_press(&button_b, now_us);
        const bool c_pressed = button_take_press(&button_c, now_us);

        // C ưu tiên dừng. Nếu A và B cùng được đọc, đăng ký A trước B.
        if (c_pressed)
        {
            core1_stop_all_tasks();
        }
        else if (a_pressed || b_pressed)
        {
            core1_start_tasks(a_pressed, b_pressed);
        }

        sleep_ms(BUTTON_POLL_MS);
    }
}
//==============================================================================
