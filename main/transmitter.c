#include "transmitter.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_mac.h"

static const char *TAG = "CSI_TX";

// 802.11 Action frame template for testing (Category: Vendor Specific)
// This structure includes MAC header and a small payload
static const uint8_t action_frame_template[] = {
    // Frame Control (Action frame: Type 0, Subtype 13 -> 0x00 0xD0)
    0xD0, 0x00, 
    // Duration ID
    0x00, 0x00, 
    // Address 1 (Destination MAC - Broadcast by default, can be overridden)
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    // Address 2 (Source MAC - will be filled later)
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    // Address 3 (BSSID - we'll just use Broadcast or Source MAC)
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    // Sequence Control
    0x00, 0x00,
    // --- Payload Starts Here ---
    // Action Category (Vendor specific = 127 / 0x7F)
    0x7F,
    // OUI (Espressif: 18:fe:34, just an example)
    0x18, 0xFE, 0x34,
    // OUI Type
    0x01,
    // Dummy payload data to make frame a bit longer
    'E', 'S', 'P', '3', '2', '_', 'C', 'S', 'I', '_', 'T', 'X'
};

static void tx_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Transmitter task started.");

    uint8_t frame[sizeof(action_frame_template)];
    memcpy(frame, action_frame_template, sizeof(action_frame_template));

    // Get our base MAC address and set it as Source (Address 2)
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    memcpy(&frame[10], mac, 6);

    uint16_t seq_num = 0;

    // Send a packet every 10ms (100 Hz) to ensure good CSI resolution
    const TickType_t xDelay = 10 / portTICK_PERIOD_MS;

    while (1) {
        // Update sequence number
        frame[22] = (seq_num & 0x0F) << 4; // fragment num = 0
        frame[23] = (seq_num >> 4) & 0xFF; // sequence num
        seq_num++;

        // Send raw 802.11 frame (Requires STA interface to be started)
        esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, frame, sizeof(frame), true);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to send packet: %s", esp_err_to_name(err));
        }

        vTaskDelay(xDelay);
    }
}

void transmitter_start(void)
{
    xTaskCreatePinnedToCore(tx_task, "csi_tx_task", 4096, NULL, 5, NULL, 0);
}
