#include "stdio.h"
#include "stdint.h"
#include "led_strip.h"
#include "esp_check.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void) {
    led_strip_config_t strip_config = {
        .strip_gpio_num = 48,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags = {
            .invert_out = false,
        }
    };

    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000,
        .mem_block_symbols = 64,
        .flags = {
            .with_dma = false,
        }
    };

    led_strip_handle_t led_strip;

    ESP_ERROR_CHECK(led_strip_new_rmt_device(
        &strip_config,
        &rmt_config,
        &led_strip
    ));

    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << 15),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button_config));

    const uint8_t colors[6][3] = {
        {255, 0, 0},
        {0, 255, 0},
        {0, 0, 255},
        {255, 255, 0},
        {0, 255, 255},
        {255, 0, 255}
    };

    int color_index = -1;
    int stable_state = 1;
    int last_reading = 1;

    int64_t last_debounce_time = 0;
    const int64_t debounce_delay = 50000;

    while (1) {
        int reading = gpio_get_level(15);

        if (reading != last_reading) {
            last_debounce_time = esp_timer_get_time();
        }

        if ((esp_timer_get_time() - last_debounce_time) > debounce_delay) {
            if (reading != stable_state) {
                stable_state = reading;

                if (stable_state == 0) {
                    color_index = (color_index + 1) % 6;

                    ESP_ERROR_CHECK(led_strip_set_pixel(
                        led_strip,
                        0,
                        colors[color_index][0],
                        colors[color_index][1],
                        colors[color_index][2]
                    ));

                    ESP_ERROR_CHECK(led_strip_refresh(led_strip));

                    printf("Cor alterada! Indice: %d\n", color_index);
                }
            }
        }

        last_reading = reading;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
