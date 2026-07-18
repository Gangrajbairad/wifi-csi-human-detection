#ifndef DETECTION_LOGIC_H
#define DETECTION_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Processes a new filtered CSI average amplitude value.
 *
 * This function handles the sliding window, calibration phase, 
 * standard deviation calculation, and detection triggering.
 * 
 * @param avg_amplitude The average CSI amplitude for the current packet.
 * @param rssi The RSSI of the received packet.
 */
void process_csi_amplitude(float avg_amplitude, int8_t rssi);

#endif // DETECTION_LOGIC_H
