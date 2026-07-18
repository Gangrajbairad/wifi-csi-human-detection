#ifndef CSI_PROCESSING_H
#define CSI_PROCESSING_H

#include "esp_wifi_types.h"

/**
 * @brief Process raw CSI data buffer.
 *
 * This function extracts the CSI amplitude from the real and imaginary values
 * of the valid subcarriers, computes the average amplitude across these subcarriers,
 * and passes the result to the detection logic.
 *
 * @param info Pointer to the CSI info structure provided by the Wi-Fi driver.
 */
void process_csi_data(wifi_csi_info_t *info);

#endif // CSI_PROCESSING_H
