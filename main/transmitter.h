#ifndef TRANSMITTER_H
#define TRANSMITTER_H

/**
 * @brief Initialize and start the Wi-Fi Transmitter logic.
 *
 * This will create a FreeRTOS task that periodically sends 802.11 packets
 * (e.g., Action frames) on the configured Wi-Fi channel.
 */
void transmitter_start(void);

#endif // TRANSMITTER_H
