#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"

#define BUTTON_GPIO GPIO_NUM_4

static const char *TAG = "button";

void app_main(void) {
    const gpio_config_t btn_cfg = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&btn_cfg));
    
    int last_level = gpio_get_level(BUTTON_GPIO);
    ESP_LOGI(TAG, "Muc ban dau: %d", last_level);

    while (1) {
        int level = gpio_get_level(BUTTON_GPIO);
        if (level != last_level) {
            ESP_LOGI(TAG, "GPIO%d: %d -> %d", BUTTON_GPIO, last_level, level);
            last_level = level;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
