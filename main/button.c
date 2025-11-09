#include "button.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "BUTTON";

typedef struct {
    gpio_num_t pin;
    int state;
} button_t;

static button_t buttons[MAX_BUTTONS];
static int button_count = 0;

void button_init(void)
{
    button_count = 0;
    ESP_LOGI(TAG, "Inisialisasi sistem tombol (maks %d tombol)", MAX_BUTTONS);
}

void button_register(gpio_num_t pin)
{
    if (button_count >= MAX_BUTTONS) {
        ESP_LOGE(TAG, "Jumlah tombol melebihi batas %d", MAX_BUTTONS);
        return;
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    buttons[button_count].pin = pin;
    buttons[button_count].state = gpio_get_level(pin);
    ESP_LOGI(TAG, "Tombol %d terdaftar di GPIO %d", button_count, pin);

    button_count++;
}

int button_count_get(void)
{
    return button_count;
}

bool button_get_state(int id)
{
    if (id < 0 || id >= button_count)
        return -1;

    static int lastState[MAX_BUTTONS] = {0};
    static int stableState[MAX_BUTTONS] = {0};
    static int64_t lastChange[MAX_BUTTONS] = {0};
    const int debounceTime = 30; 

    int current = gpio_get_level(buttons[id].pin);
    int64_t now = esp_timer_get_time() / 1000; 

    if (current != lastState[id]) {
        lastState[id] = current;
        lastChange[id] = now;
    }

    if ((now - lastChange[id]) > debounceTime) {
        stableState[id] = current;
    }

    return stableState[id];
}

bool button_check_hold_release(int id, int hold_time_ms, int active_time_ms)
{
    if (id < 0 || id >= button_count)
        return true;

    static int64_t pressStart[MAX_BUTTONS] = {0};
    static bool holdDetected[MAX_BUTTONS] = {false};
    static int64_t activeStart[MAX_BUTTONS] = {0};

    int state = button_get_state(id);
    int64_t now = esp_timer_get_time() / 1000;

    if (state == 0) {
        if (pressStart[id] == 0)
            pressStart[id] = now;
        if ((now - pressStart[id]) >= hold_time_ms)
            holdDetected[id] = true;
    } else {
        if (holdDetected[id] && activeStart[id] == 0)
            activeStart[id] = now;
        pressStart[id] = 0;
        holdDetected[id] = false;
    }

    if (activeStart[id] > 0) {
        if ((now - activeStart[id]) <= active_time_ms)
            return false;
        else
            activeStart[id] = 0;
    }

    return true;
}

bool button_toggle_delay(int id, int active_time_ms)
{
    if (id < 0 || id >= button_count)
        return true;

    static bool triggered[MAX_BUTTONS] = {false};
    static int64_t activeStart[MAX_BUTTONS] = {0};

    int state = button_get_state(id);
    int64_t now = esp_timer_get_time() / 1000;
    bool output = true;

    if (state == 0) {
        if (!triggered[id]) {
            triggered[id] = true;
            activeStart[id] = now;
            output = false;
        } else if ((now - activeStart[id]) < active_time_ms) {
            output = false;
        } else {
            output = true;
        }
    } else {
        triggered[id] = false;
        activeStart[id] = 0;
        output = true;
    }

    return output;
}

bool button_toggle(int id)
{
    if (id < 0 || id >= button_count)
        return false;

    static bool state[MAX_BUTTONS] = {false};
    static bool pressedLast[MAX_BUTTONS] = {false};

    int current = button_get_state(id);
    if (current == 0) { 
        if (!pressedLast[id]) {
            state[id] = !state[id];
            pressedLast[id] = true;
        }
    } else { 
        pressedLast[id] = false;
    }

    return state[id];
}