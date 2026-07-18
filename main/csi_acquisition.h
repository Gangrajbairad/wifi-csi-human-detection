#ifndef CSI_ACQUISITION_H
#define CSI_ACQUISITION_H

/**
 * @brief Initialize CSI acquisition.
 *
 * Configures the Wi-Fi interface for CSI data collection, sets the CSI configuration
 * (e.g., enabling LLTF, HT-LTF), and registers the callback function to receive CSI data.
 */
void csi_acquisition_init(void);

#endif // CSI_ACQUISITION_H
