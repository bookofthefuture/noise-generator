#ifndef CAN_READER_H
#define CAN_READER_H

#include <Arduino.h>
#include "config.h"
#include "driver/twai.h"

class CANReader {
public:
    CANReader();

    // Initialize the CAN bus interface
    bool begin(uint32_t baudRate = CAN_SPEED);

    // Update - call this regularly to process CAN messages
    void update();

    // Get current values
    float getCurrentSpeed();    // Returns current speed in km/h (or mph)
    float getCurrentRPM();      // Returns current motor RPM

    // Configuration
    void setConfig(const CANConfig& config);
    CANConfig getConfig();

    // Statistics
    uint32_t getMessagesReceived();
    uint32_t getErrorCount();

    // Check if we're receiving valid data
    bool isReceivingData();
    uint32_t getTimeSinceLastMessage();  // milliseconds

private:
    CANConfig config_;
    float currentSpeed_;
    float currentRPM_;
    uint32_t messagesReceived_;
    uint32_t errorCount_;
    uint32_t lastMessageTime_;

    // Parse speed from CAN message
    float parseSpeed(const twai_message_t& message);

    // Parse RPM from CAN message
    float parseRPM(const twai_message_t& message);

    // Extract value from message data
    uint16_t extractValue(const uint8_t* data, uint8_t offset);
};

#endif // CAN_READER_H
