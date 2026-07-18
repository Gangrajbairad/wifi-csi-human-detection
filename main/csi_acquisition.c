#include "csi_acquisition.h"
#include "csi_processing.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_mac.h"
#include <string.h>
#include "sdkconfig.h"

static const char *TAG = "CSI_ACQ";

// Global for filtering MAC
static uint8_t target_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static bool filter_by_mac = false;

// Convert string MAC "AA:BB:CC:DD:EE:FF" to uint8_t array
static void parse_mac(const char* mac_str, uint8_t* mac_out) {
    if (sscanf(mac_str, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx", 
               &mac_out[0], &mac_out[1], &mac_out[2], 
               &mac_out[3], &mac_out[4], &mac_out[5]) == 6) {
        
        // If it is not the broadcast MAC, enable filtering
        uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        if (memcmp(mac_out, broadcast, 6) != 0) {
            filter_by_mac = true;
            ESP_LOGI(TAG, "Will filter CSI packets from MAC: %02x:%02x:%02x:%02x:%02x:%02x",
                     mac_out[0], mac_out[1], mac_out[2], mac_out[3], mac_out[4], mac_out[5]);
        } else {
            ESP_LOGI(TAG, "Accepting CSI from all transmitters");
        }
    } else {
        ESP_LOGE(TAG, "Failed to parse MAC address from config.");
    }
}

static void wifi_csi_rx_cb(void *ctx, wifi_csi_info_t *info)
{
    if (!info) return;

    if (filter_by_mac) {
        if (memcmp(info->mac, target_mac, 6) != 0) {
            // Not from our target TX, ignore
            return;
        }
    }

    // Pass the raw CSI data to the processing module
    process_csi_data(info);
}

void csi_acquisition_init(void)
{
    ESP_LOGI(TAG, "Initializing CSI Acquisition");

    // Parse the Target MAC from configuration
    parse_mac(CONFIG_CSI_TX_MAC_ADDR, target_mac);

    wifi_csi_config_t csi_config = {
        .lltf_en           = true,
        .htltf_en          = true,
        .stbc_htltf2_en    = true,
        .ltf_merge_en      = true,
        .channel_filter_en = true,
        .manu_scale        = false,
        .shift             = false,
    };

    ESP_ERROR_CHECK(esp_wifi_set_csi_config(&csi_config));
    ESP_ERROR_CHECK(esp_wifi_set_csi_rx_cb(wifi_csi_rx_cb, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_csi(true));
    
    ESP_LOGI(TAG, "CSI Acquisition started successfully");
}
