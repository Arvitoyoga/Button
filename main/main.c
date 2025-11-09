#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "button.h"
#include "esp_log.h"
#include "esp_timer.h"

#define TAG "MAIN"

void app_main(void)
{
    button_init();

    button_register(GPIO_NUM_14);
    button_register(GPIO_NUM_27);
    button_register(GPIO_NUM_26);
    button_register(GPIO_NUM_25);

    int n = button_count_get();
    ESP_LOGI(TAG, "Total tombol aktif: %d", n);

    while (1)
    {
        bool A = button_get_state(0);
        bool B = button_check_hold_release(1, 500,3000);
        bool C = button_toggle_delay(2,500);
        bool D = button_toggle(3);

        ESP_LOGI("OUT:", "A: %d | B: %d | C: %d | D: %d ", A,B,C,D);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
