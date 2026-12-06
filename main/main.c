#include <stdio.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include <stdbool.h>

#define BUTTON_GPIO GPIO_NUM_4

#define DEBOUNCE_US  30000U

static const char *TAG = "button";

static volatile bool button_pressed_flag = false;

static volatile uint32_t last_edge_us = 0;

static void IRAM_ATTR button_isr_handler(void *arg) {
    (void)arg;
    last_edge_us = (uint32_t)esp_timer_get_time();
    button_pressed_flag = true;
}

void app_main(void) {
    const gpio_config_t btn_cfg = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&btn_cfg));

    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));

    ESP_ERROR_CHECK(gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL));

    ESP_LOGI(TAG, "San sang! Hay nhan nut...");
    int press_count = 0;

    while (1) {
        if (button_pressed_flag) {
            uint32_t now = (uint32_t)esp_timer_get_time();
            if (now - last_edge_us >= DEBOUNCE_US) {
                button_pressed_flag = false;
                if (!gpio_get_level(BUTTON_GPIO)) {
                    press_count++;
                    ESP_LOGI(TAG, "Nut duoc nhan! (lan thu %d)", press_count);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
