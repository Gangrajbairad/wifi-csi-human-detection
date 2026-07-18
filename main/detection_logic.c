#include "detection_logic.h"
#include "led_control.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <math.h>
#include "sdkconfig.h"

static const char *TAG = "DETECT";

#define WINDOW_SIZE CONFIG_CSI_SLIDING_WINDOW_SIZE
#define CALIBRATION_TIME_US (CONFIG_CSI_CALIBRATION_TIME_MS * 1000ULL)
#define STD_DEV_MULTIPLIER CONFIG_CSI_STD_DEV_MULTIPLIER
#define CONSECUTIVE_DETECTIONS_REQ CONFIG_CSI_CONSECUTIVE_DETECTIONS

typedef enum {
    STATE_CALIBRATING,
    STATE_MONITORING
} detection_state_t;

static detection_state_t current_state = STATE_CALIBRATING;
static int64_t calibration_start_time = 0;

static float window[WINDOW_SIZE];
static int window_idx = 0;
static int window_count = 0;

// Calibration variables
static float cal_sum = 0.0f;
static float cal_sum_sq = 0.0f;
static int cal_samples = 0;

// Baseline and Threshold
static float baseline_mean = 0.0f;
static float baseline_std_dev = 0.0f;
static float detection_threshold = 0.0f;

static int consecutive_detections = 0;
static uint32_t packet_count = 0;

static float calculate_std_dev(void)
{
    if (window_count == 0) return 0.0f;

    float sum = 0.0f;
    for (int i = 0; i < window_count; i++) {
        sum += window[i];
    }
    float mean = sum / window_count;

    float sq_diff_sum = 0.0f;
    for (int i = 0; i < window_count; i++) {
        float diff = window[i] - mean;
        sq_diff_sum += (diff * diff);
    }
    
    return sqrt(sq_diff_sum / window_count);
}

void process_csi_amplitude(float avg_amplitude, int8_t rssi)
{
    packet_count++;
    int64_t now = esp_timer_get_time();

    if (calibration_start_time == 0) {
        calibration_start_time = now;
        ESP_LOGI(TAG, "Calibration Started. Keep the room empty for %d ms...", CONFIG_CSI_CALIBRATION_TIME_MS);
    }

    // Add to sliding window
    window[window_idx] = avg_amplitude;
    window_idx = (window_idx + 1) % WINDOW_SIZE;
    if (window_count < WINDOW_SIZE) {
        window_count++;
    }

    if (current_state == STATE_CALIBRATING) {
        // Accumulate for baseline
        cal_sum += avg_amplitude;
        cal_sum_sq += (avg_amplitude * avg_amplitude);
        cal_samples++;

        if (now - calibration_start_time >= CALIBRATION_TIME_US) {
            // Finish calibration
            baseline_mean = cal_sum / cal_samples;
            float variance = (cal_sum_sq / cal_samples) - (baseline_mean * baseline_mean);
            baseline_std_dev = variance > 0 ? sqrt(variance) : 0;
            
            detection_threshold = baseline_mean + (STD_DEV_MULTIPLIER * baseline_std_dev);

            current_state = STATE_MONITORING;
            ESP_LOGI(TAG, "Calibration Complete!");
            ESP_LOGI(TAG, "Samples: %d, Mean: %.2f, StdDev: %.2f", cal_samples, baseline_mean, baseline_std_dev);
            ESP_LOGI(TAG, "Threshold set to: %.2f", detection_threshold);
        }
    } 
    else if (current_state == STATE_MONITORING) {
        // Only calculate std dev when window is full to avoid false positives early on
        if (window_count == WINDOW_SIZE) {
            float current_std_dev = calculate_std_dev();
            bool is_detected = false;

            if (current_std_dev > detection_threshold) {
                consecutive_detections++;
                if (consecutive_detections >= CONSECUTIVE_DETECTIONS_REQ) {
                    is_detected = true;
                    trigger_detection_led();
                    // Reset counter to require N more for another trigger (or could keep it pegged)
                    consecutive_detections = 0; 
                }
            } else {
                consecutive_detections = 0;
            }

            // Print debugging info periodically or continuously (could be rate limited)
            if (packet_count % 10 == 0) { // Print every 10 packets to not flood console
                ESP_LOGI(TAG, "PKT: %lu | RSSI: %d | AvgAmp: %.2f | StdDev: %.2f | Thresh: %.2f | Detect: %s",
                         packet_count, rssi, avg_amplitude, current_std_dev, detection_threshold, 
                         is_detected ? "YES" : "NO");
            }
        }
    }
}
