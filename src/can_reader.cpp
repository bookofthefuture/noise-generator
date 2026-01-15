#include "can_reader.h"

CANReader::CANReader()
    : currentSpeed_(0.0f),
      currentRPM_(0.0f),
      messagesReceived_(0),
      errorCount_(0),
      lastMessageTime_(0) {
    config_ = DEFAULT_CAN_CONFIG;
}

bool CANReader::begin(uint32_t baudRate) {
    // Configure TWAI timing
    twai_timing_config_t t_config;
    switch (baudRate) {
        case 1000000:
            t_config = TWAI_TIMING_CONFIG_1MBITS();
            break;
        case 500000:
            t_config = TWAI_TIMING_CONFIG_500KBITS();
            break;
        case 250000:
            t_config = TWAI_TIMING_CONFIG_250KBITS();
            break;
        default:
            Serial.println("Unsupported CAN baud rate");
            return false;
    }

    // Configure TWAI filter - accept all messages
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    // Configure TWAI general settings
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)CAN_TX_PIN,
        (gpio_num_t)CAN_RX_PIN,
        TWAI_MODE_NORMAL
    );

    // Install TWAI driver
    esp_err_t result = twai_driver_install(&g_config, &t_config, &f_config);
    if (result != ESP_OK) {
        Serial.printf("Failed to install TWAI driver: %d\n", result);
        return false;
    }

    // Start TWAI driver
    result = twai_start();
    if (result != ESP_OK) {
        Serial.printf("Failed to start TWAI driver: %d\n", result);
        return false;
    }

    Serial.printf("CAN bus initialized at %d bps\n", baudRate);
    return true;
}

void CANReader::update() {
    twai_message_t message;

    // Process all available messages
    while (twai_receive(&message, 0) == ESP_OK) {
        messagesReceived_++;
        lastMessageTime_ = millis();

        // Check if this is a speed message
        if (message.identifier == config_.speed_msg_id) {
            currentSpeed_ = parseSpeed(message);
        }

        // Check if this is an RPM message
        if (message.identifier == config_.rpm_msg_id) {
            currentRPM_ = parseRPM(message);
        }
    }

    // Check for errors
    twai_status_info_t status;
    if (twai_get_status_info(&status) == ESP_OK) {
        if (status.state == TWAI_STATE_BUS_OFF) {
            Serial.println("CAN bus off - attempting recovery");
            twai_initiate_recovery();
            errorCount_++;
        }
    }
}

float CANReader::getCurrentSpeed() {
    return currentSpeed_;
}

float CANReader::getCurrentRPM() {
    return currentRPM_;
}

void CANReader::setConfig(const CANConfig& config) {
    config_ = config;
}

CANConfig CANReader::getConfig() {
    return config_;
}

uint32_t CANReader::getMessagesReceived() {
    return messagesReceived_;
}

uint32_t CANReader::getErrorCount() {
    return errorCount_;
}

bool CANReader::isReceivingData() {
    return (millis() - lastMessageTime_) < 1000;  // Data within last second
}

uint32_t CANReader::getTimeSinceLastMessage() {
    return millis() - lastMessageTime_;
}

float CANReader::parseSpeed(const twai_message_t& message) {
    // Extract 16-bit value from message
    uint16_t rawValue = extractValue(message.data, config_.speed_byte_offset);

    // Apply scaling factor
    float speed = rawValue * config_.speed_scale_factor;

    return speed;
}

float CANReader::parseRPM(const twai_message_t& message) {
    // Extract 16-bit value from message
    uint16_t rawValue = extractValue(message.data, config_.rpm_byte_offset);

    // Apply scaling factor
    float rpm = rawValue * config_.rpm_scale_factor;

    return rpm;
}

uint16_t CANReader::extractValue(const uint8_t* data, uint8_t offset) {
    // Extract 16-bit big-endian value
    // Adjust this if your vehicle uses little-endian or different byte ordering
    uint16_t value = (data[offset] << 8) | data[offset + 1];

    return value;
}
