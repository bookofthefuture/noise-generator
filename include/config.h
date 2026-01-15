#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Pin Definitions
// CAN Bus (TWAI) - ESP32-S3 compatible pins
#define CAN_TX_PIN          17      // TWAI TX
#define CAN_RX_PIN          16      // TWAI RX

// I2S Audio Output for PCM5102 DAC
#define I2S_BCK_PIN         4       // Bit clock (BCLK)
#define I2S_WS_PIN          5       // Word select (LRCK/Frame sync)
#define I2S_DATA_PIN        6       // Data out (DIN)
#define I2S_PORT            I2S_NUM_0

// Status indicators
#define STATUS_LED_PIN      2       // Built-in LED
#define CONFIG_BUTTON_PIN   0       // Boot button for config mode

// CAN Bus Configuration
// These should match your vehicle's CAN bus settings
#define CAN_SPEED           500000  // 500 kbps (common for automotive)
// Alternative speeds: 250000, 1000000

// Audio Configuration
#define AUDIO_SAMPLE_RATE   44100   // Hz - CD quality (I2S can handle high rates easily)
#define AUDIO_BUFFER_SIZE   512     // samples - larger buffer for I2S DMA
#define AUDIO_BITS_PER_SAMPLE 16    // 16-bit audio for PCM5102

// Volume control (0-255, where 255 is maximum)
#define DEFAULT_VOLUME      180     // ~70% volume to avoid clipping

// CAN Message IDs - CONFIGURE THESE FOR YOUR VEHICLE
// Example values - replace with your actual CAN IDs
struct CANConfig {
    uint32_t speed_msg_id;          // CAN message ID for wheel speed
    uint8_t speed_byte_offset;      // Byte offset in message
    float speed_scale_factor;       // Conversion factor to km/h or mph

    uint32_t rpm_msg_id;            // CAN message ID for motor RPM
    uint8_t rpm_byte_offset;        // Byte offset in message
    float rpm_scale_factor;         // Conversion factor to actual RPM

    bool use_speed_mode;            // true = use speed, false = use RPM
};

// Default CAN configuration - UPDATE THESE VALUES
const CANConfig DEFAULT_CAN_CONFIG = {
    .speed_msg_id = 0x200,          // Example: Replace with your speed message ID
    .speed_byte_offset = 0,         // Example: Speed data starts at byte 0
    .speed_scale_factor = 0.01,     // Example: raw value * 0.01 = km/h

    .rpm_msg_id = 0x300,            // Example: Replace with your RPM message ID
    .rpm_byte_offset = 0,           // Example: RPM data starts at byte 0
    .rpm_scale_factor = 1.0,        // Example: raw value = actual RPM

    .use_speed_mode = true          // Start in speed-based mode
};

// Sound Design Parameters
#define MIN_FREQUENCY       40.0    // Hz - low rumble at idle/slow speed
#define MAX_FREQUENCY       800.0   // Hz - high whine at max speed
#define MIN_SPEED_THRESHOLD 5.0     // km/h - minimum speed to make sound
#define MAX_SPEED_VALUE     100.0   // km/h - speed at which we reach max frequency

#define MIN_RPM_THRESHOLD   500     // RPM - minimum RPM to make sound
#define MAX_RPM_VALUE       6000    // RPM - RPM at which we reach max frequency

// Synthesis parameters
#define NUM_HARMONICS       3       // Number of harmonic layers
#define MODULATION_DEPTH    0.3     // FM modulation amount (0.0 to 1.0)
#define RAMP_RATE          10.0     // Hz/second - how quickly frequency changes

#endif // CONFIG_H
