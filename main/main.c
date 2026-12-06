#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "button.h"

static const char *TAG = "main";

static void on_button_a(gpio_num_t gpio) {
    static int count = 0;
    count++;
    ESP_LOGI(TAG, "Nut A (GPIO%d) nhan lan %d", gpio, count);
}

static void on_button_b(gpio_num_t gpio) {
    static int count = 0;
    count++;
    ESP_LOGI(TAG, "Nut B (GPIO%d) nhan lan %d", gpio, count);
}

void app_main(void) {
    ESP_ERROR_CHECK(button_init());
    ESP_ERROR_CHECK(button_add(GPIO_NUM_4, on_button_a));
    ESP_ERROR_CHECK(button_add(GPIO_NUM_18, on_button_b));
    ESP_LOGI(TAG, "San sang! Nhan nut A (GPIO4) hoac B (GPIO18)");

    while (1) {
        button_poll();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}