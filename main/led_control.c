#include "led_control.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "sdkconfig.h"

static const char *TAG = "LED_CTRL";
static TimerHandle_t led_timer = NULL;

#define LED_ON_TIME_MS 2000

static void led_timer_callback(TimerHandle_t xTimer)
{
    // Turn off LED
    gpio_set_level(CONFIG_DETECTION_LED_GPIO, 0);
    ESP_LOGI(TAG, "Detection LED turned OFF");
}

void led_control_init(void)
{
    ESP_LOGI(TAG, "Initializing LED on GPIO %d", CONFIG_DETECTION_LED_GPIO);
    gpio_reset_pin(CONFIG_DETECTION_LED_GPIO);
    gpio_set_direction(CONFIG_DETECTION_LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(CONFIG_DETECTION_LED_GPIO, 0);

    led_timer = xTimerCreate(
        "led_timer",
        pdMS_TO_TICKS(LED_ON_TIME_MS),
        pdFALSE, // Auto-reload is false (one-shot)
        (void *)0,
        led_timer_callback
    );
    
    if (led_timer == NULL) {
        ESP_LOGE(TAG, "Failed to create LED timer");
    }
}

void trigger_detection_led(void)
{
    if (led_timer != NULL) {
        // Turn on LED
        gpio_set_level(CONFIG_DETECTION_LED_GPIO, 1);
        ESP_LOGI(TAG, "Detection LED turned ON!");
        
        // Reset/Start the timer
        xTimerReset(led_timer, 0);
    }
}
