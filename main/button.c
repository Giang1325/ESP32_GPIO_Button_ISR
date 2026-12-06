#include <stdbool.h>
#include <stdint.h>
#include "button.h"
#include "esp_attr.h"
#include "esp_timer.h"

typedef struct {
    gpio_num_t gpio;
    button_callback_t callback;
    volatile bool pressed_flag;
    volatile uint32_t last_edge_us;
} button_t;

#define BUTTON_MAX  4

static button_t s_buttons[BUTTON_MAX];
static int s_count = 0;

static void IRAM_ATTR button_isr(void *arg) {
    button_t *btn = (button_t *)arg;
    btn->last_edge_us = (uint32_t)esp_timer_get_time();
    btn->pressed_flag = true;
}

esp_err_t button_init(void) {
    return gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
}

esp_err_t button_add(gpio_num_t gpio, button_callback_t callback) {
    if (s_count >= BUTTON_MAX) {
        return ESP_ERR_NO_MEM;
    }
    if (callback == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    button_t *btn = &s_buttons[s_count];
    btn->gpio = gpio;
    btn->callback = callback;
    btn->pressed_flag = false;
    btn->last_edge_us = 0;

    const gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_isr_handler_add(gpio, button_isr, btn);
    if (err != ESP_OK) {
        return err;
    }

    s_count++;
    return ESP_OK;
}

#define DEBOUNCE_US  30000U

void button_poll(void) {
    for (int i = 0; i < s_count; i++) {
        button_t *btn = &s_buttons[i];

        if (!btn->pressed_flag) {
            continue;
        }
        uint32_t last = btn->last_edge_us;
        uint32_t now  = (uint32_t)esp_timer_get_time();
        if (now - last >= DEBOUNCE_US) {
            btn->pressed_flag = false;
            if (gpio_get_level(btn->gpio) == 0) {
                btn->callback(btn->gpio);
            }
        }
    }
}