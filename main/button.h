#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

typedef void (*button_callback_t)(gpio_num_t gpio);

esp_err_t button_init(void);
esp_err_t button_add(gpio_num_t gpio, button_callback_t callback);
void button_poll(void);