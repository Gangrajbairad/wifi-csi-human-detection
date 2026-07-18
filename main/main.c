#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "sdkconfig.h"

#include "led_control.h"
#include "transmitter.h"
#include "csi_acquisition.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize TCP/IP and Event Loop
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Initialize LED Control
#ifdef CONFIG_CSI_DEVICE_ROLE_RX
    led_control_init();
#endif

    // Initialize Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    
#ifdef CONFIG_CSI_DEVICE_ROLE_TX
    // Start Transmitter mode
    ESP_LOGI(TAG, "Starting device in TRANSMITTER mode...");
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_CSI_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE));
    
    transmitter_start();
#else
    // Start Receiver (CSI Acquisition) mode
    ESP_LOGI(TAG, "Starting device in RECEIVER mode...");
    // Promiscuous mode is generally used for CSI
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_NULL)); // Or STA if connected to AP, but NULL + Promiscuous is cleaner for raw sniffing
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_CSI_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE));
    
    csi_acquisition_init();
#endif
}
