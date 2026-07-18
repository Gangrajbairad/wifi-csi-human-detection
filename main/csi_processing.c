#include "csi_processing.h"
#include "detection_logic.h"
#include "esp_log.h"
#include <math.h>

static const char *TAG = "CSI_PROC";

void process_csi_data(wifi_csi_info_t *info)
{
    if (!info || !info->buf || info->len == 0) {
        return;
    }

    int8_t *csi_data = info->buf;
    uint16_t csi_len = info->len;
    
    // Each subcarrier has an imaginary (int8) and real (int8) part.
    // Length is in bytes, so number of subcarriers is len / 2.
    int num_subcarriers = csi_len / 2;
    
    if (num_subcarriers <= 0) return;

    float sum_amplitude = 0.0f;
    int valid_subcarriers = 0;

    for (int i = 0; i < num_subcarriers; i++) {
        int8_t imaginary = csi_data[2 * i];
        int8_t real = csi_data[2 * i + 1];

        // Skip completely zero subcarriers (usually null/guard subcarriers)
        if (imaginary == 0 && real == 0) {
            continue;
        }

        // Calculate amplitude: sqrt(imag^2 + real^2)
        float amplitude = sqrtf((float)(imaginary * imaginary) + (float)(real * real));
        sum_amplitude += amplitude;
        valid_subcarriers++;
    }

    if (valid_subcarriers > 0) {
        float avg_amplitude = sum_amplitude / valid_subcarriers;
        
        // Pass the calculated average amplitude and RSSI to the detection logic
        process_csi_amplitude(avg_amplitude, info->rx_ctrl.rssi);
    }
}
