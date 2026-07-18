#ifndef LED_CONTROL_H
#define LED_CONTROL_H

/**
 * @brief Initialize the LED GPIO.
 */
void led_control_init(void);

/**
 * @brief Turn on the LED for 2 seconds (non-blocking).
 * 
 * If the LED is already on, the timer will be reset to 2 seconds.
 */
void trigger_detection_led(void);

#endif // LED_CONTROL_H
