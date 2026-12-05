// Raspberry Pi Pico W · @Kn45nb
// Core 0 quét nút và LED. Core 1 giữ duy nhất một task đến khi dọn xong.
#include "pico/stdlib.h"
#include "pico/critical_section.h"
#include "pico/cyw43_arch.h"
#include "pico/multicore.h"
#include "pico/sem.h"
#include "task1.h"
#include "task2.h"

#define POLL_US 1000u
#define LOCKOUT_US 500000u
#define STOP_DEBOUNCE_US 5000u
#define STOP_WAIT_US 33333u

typedef enum { IDLE, TASK1, TASK2 } job_t;
typedef struct {
    uint gpio;
    bool down;
    uint64_t accept_after;
} button_t;
typedef struct {
    bool sample_down;
    bool stable_down;
    uint64_t changed_at;
} debounce_t;

//VAR===
static button_t buttons[] = { { .gpio = 10 }, { .gpio = 11 }, { .gpio = 12 } };
static debounce_t stop_button;
static critical_section_t lock;
static semaphore_t wake;
static job_t active;
static uint64_t stop_deadline;
static volatile bool task1_io_error; // Quan sát lỗi bus hoặc hết hạn qua debugger.
static unsigned int error_flashes;
static uint64_t flash_start;
static bool led_on;

static bool press(button_t *button, uint32_t levels, uint64_t now)
{
    bool down = !(levels & (1u << button->gpio));
    bool edge = down && !button->down;
    button->down = down;
    if (!edge || now < button->accept_after) return false;
    button->accept_after = now + LOCKOUT_US;
    return true;
}

static bool stop_press(debounce_t *button, bool down, uint64_t now)
{
    if (down != button->sample_down) {
        button->sample_down = down;
        button->changed_at = now;
    }
    if (down == button->stable_down || now - button->changed_at < STOP_DEBOUNCE_US)
        return false;

    button->stable_down = down;
    return down;
}

static void update_led(uint64_t now)
{
    uint64_t elapsed = now - flash_start;
    bool on;
    if (error_flashes && elapsed < (2 * error_flashes - 1) * 100000u) {
        on = (elapsed / 100000u) % 2 == 0;
    } else {
        if (error_flashes) { error_flashes = 0; flash_start = now + 900000u; }
        on = now >= flash_start && (now - flash_start) % 1000000u < 100000u;
    }
    if (on != led_on) {
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
        led_on = on;
    }
}

static void read_commands(uint64_t now)
{
    const uint32_t levels = gpio_get_all();
    bool a = press(&buttons[0], levels, now);
    bool b = press(&buttons[1], levels, now);
    bool c = stop_press(&stop_button, !(levels & (1u << buttons[2].gpio)), now);
    bool start = false;
    unsigned int flashes = 0;
    critical_section_enter_blocking(&lock);
    if (c) {
        if (active != IDLE && !stop_deadline) stop_deadline = now + STOP_WAIT_US;
    } else if (a && b) {
        flashes = 3;
    } else if (a || b) {
        job_t requested = a ? TASK1 : TASK2;
        if (active == IDLE) { active = requested; start = true; }
        else if (active != requested) flashes = 2;
    }
    critical_section_exit(&lock);
    if (start) sem_release(&wake);
    if (flashes) { error_flashes = flashes; flash_start = now; }
}

static uint64_t requested_stop(void)
{
    critical_section_enter_blocking(&lock);
    uint64_t deadline = stop_deadline;
    critical_section_exit(&lock);
    return deadline;
}

static void run_display(void)
{
    task1_io_error = !task1_open();
    if (!task1_io_error && !requested_stop()) task1_render();
    while (!task1_io_error) {
        uint64_t deadline = requested_stop();
        if (deadline) {
            task1_io_error = !task1_drain(deadline);
            break;
        }
        uint64_t now = time_us_64();
        if (task1_poll(now) < 0) {
            task1_io_error = true;
            break;
        }
        if (!task1_due(now)) { sleep_us(50); continue; }

        // Bàn giao cả cặp nguyên tử đối với lệnh C. Vẽ ngoài khóa.
        critical_section_enter_blocking(&lock);
        bool submit = !stop_deadline;
        if (submit) task1_submit(time_us_64());
        critical_section_exit(&lock);
        if (submit && !requested_stop()) task1_render();
    }
    task1_close();
}

static void core1_entry(void)
{
    for (;;) {
        sem_acquire_blocking(&wake);
        critical_section_enter_blocking(&lock);
        job_t job = active;
        bool start = !stop_deadline;
        critical_section_exit(&lock);
        if (start && job == TASK1) run_display();
        if (start && job == TASK2) {
            task2_start();
            while (!task2_finished(requested_stop() != 0)) sleep_us(250);
        }
        critical_section_enter_blocking(&lock);
        active = IDLE;
        stop_deadline = 0;
        critical_section_exit(&lock);
    }
}

int main(void)
{
    if (cyw43_arch_init() != 0) return 1;
    for (unsigned int i = 0; i < 3; ++i) {
        gpio_init(buttons[i].gpio);
        gpio_set_dir(buttons[i].gpio, GPIO_IN);
        gpio_pull_up(buttons[i].gpio);
    }
    critical_section_init(&lock);
    sem_init(&wake, 0, 1);
    multicore_launch_core1(core1_entry);
    uint64_t next = time_us_64();
    for (;;) {
        uint64_t now = time_us_64();
        read_commands(now);
        update_led(now);
        next += POLL_US;
        now = time_us_64();
        if (next < now) next += ((now - next) / POLL_US + 1) * POLL_US;
        sleep_until(from_us_since_boot(next));
    }
}
