#include <Arduino.h>
#include <WiFi.h>
#include "esp_bt.h"
#include "config.h"
#include "can_reader.h"
#include "audio_synth.h"
#include "audio_output.h"

// Global objects
CANReader canReader;
AudioSynthesizer synth;
AudioOutput audioOut;

// State variables
CANConfig currentConfig;
bool useSpeedMode = true;  // true = speed-based, false = RPM-based
uint32_t lastStatsTime = 0;
uint32_t lastButtonCheck = 0;
bool lastButtonState = HIGH;
bool testMode = false;  // Test mode for simulating CAN data

// Function prototypes
void setupSerial();
void setupStatusLED();
void updateStatusLED();
void checkConfigButton();
void printStats();
void handleSerialCommands();
void printHelp();
void runTestSweep();
void runTestHold(float value);
void runTestRamp();

void setup() {
    // Initialize serial for debugging and configuration
    setupSerial();

    // Disable WiFi and Bluetooth to reduce noise on DAC
    // The radio causes significant interference with audio
    WiFi.mode(WIFI_OFF);
    btStop();

    Serial.println("\n=================================");
    Serial.println("EV Noise Generator");
    Serial.println("=================================\n");
    Serial.println("WiFi/BT disabled for clean audio\n");

    // Setup status LED
    setupStatusLED();

    // Load configuration
    currentConfig = DEFAULT_CAN_CONFIG;
    useSpeedMode = currentConfig.use_speed_mode;

    // Initialize CAN bus reader
    Serial.println("Initializing CAN bus...");
    if (!canReader.begin(CAN_SPEED)) {
        Serial.println("ERROR: Failed to initialize CAN bus!");
        Serial.println("Check wiring and CAN transceiver.");
        while (1) {
            digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN));
            delay(200);  // Fast blink on error
        }
    }
    canReader.setConfig(currentConfig);

    // Initialize audio synthesizer
    Serial.println("Initializing audio synthesizer...");
    synth.begin();
    synth.setVolume(DEFAULT_VOLUME);

    // Initialize audio output
    Serial.println("Initializing I2S audio output...");
    if (!audioOut.begin()) {
        Serial.println("ERROR: Failed to initialize I2S audio output!");
        while (1) {
            digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN));
            delay(100);  // Very fast blink on error
        }
    }

    Serial.println("\nSystem ready!");
    Serial.println("Type 'help' for configuration commands.\n");

    printHelp();
}

void loop() {
    // Update CAN reader
    canReader.update();

    // Check for mode switch button
    checkConfigButton();

    // Update synthesizer based on mode
    if (useSpeedMode) {
        float speed = canReader.getCurrentSpeed();
        synth.setSpeed(speed);
    } else {
        float rpm = canReader.getCurrentRPM();
        synth.setRPM(rpm);
    }

    // Generate and output audio samples
    // I2S handles buffering via DMA, so we can generate samples continuously
    if (audioOut.isReady()) {
        int16_t sample = synth.getNextSample();
        audioOut.writeSample(sample);
    }

    // Update status LED
    updateStatusLED();

    // Print stats periodically
    if (millis() - lastStatsTime > 2000) {
        printStats();
        lastStatsTime = millis();
    }

    // Handle serial commands
    handleSerialCommands();
}

void setupSerial() {
    Serial.begin(115200);
    delay(100);  // Wait for serial to stabilize
}

void setupStatusLED() {
    pinMode(STATUS_LED_PIN, OUTPUT);
    pinMode(CONFIG_BUTTON_PIN, INPUT_PULLUP);
}

void updateStatusLED() {
    // Blink pattern based on state
    static uint32_t lastBlink = 0;
    static bool ledState = false;

    if (canReader.isReceivingData()) {
        // Normal operation - slow blink
        if (millis() - lastBlink > 1000) {
            ledState = !ledState;
            digitalWrite(STATUS_LED_PIN, ledState);
            lastBlink = millis();
        }
    } else {
        // No CAN data - fast blink
        if (millis() - lastBlink > 250) {
            ledState = !ledState;
            digitalWrite(STATUS_LED_PIN, ledState);
            lastBlink = millis();
        }
    }
}

void checkConfigButton() {
    // Debounce button with simple timing
    if (millis() - lastButtonCheck < 50) {
        return;
    }
    lastButtonCheck = millis();

    bool buttonState = digitalRead(CONFIG_BUTTON_PIN);

    // Detect button press (falling edge)
    if (buttonState == LOW && lastButtonState == HIGH) {
        // Toggle mode
        useSpeedMode = !useSpeedMode;

        Serial.println("\n--- Mode Changed ---");
        Serial.printf("Now using: %s\n\n",
                      useSpeedMode ? "SPEED mode" : "RPM mode");
    }

    lastButtonState = buttonState;
}

void printStats() {
    Serial.println("\n--- Status ---");

    // CAN bus stats
    Serial.printf("CAN Messages: %u (errors: %u)\n",
                  canReader.getMessagesReceived(),
                  canReader.getErrorCount());

    if (canReader.isReceivingData()) {
        Serial.printf("Speed: %.1f km/h\n", canReader.getCurrentSpeed());
        Serial.printf("RPM: %.0f\n", canReader.getCurrentRPM());
        Serial.printf("Mode: %s\n", useSpeedMode ? "SPEED" : "RPM");
    } else {
        Serial.printf("WARNING: No CAN data (%.1f sec)\n",
                      canReader.getTimeSinceLastMessage() / 1000.0f);
    }

    // Audio stats
    Serial.printf("Volume: %d/255\n", synth.getVolume());

    Serial.println("-------------\n");
}

void handleSerialCommands() {
    if (!Serial.available()) {
        return;
    }

    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();

    if (cmd == "help") {
        printHelp();
    }
    else if (cmd == "stats") {
        printStats();
    }
    else if (cmd == "mode") {
        useSpeedMode = !useSpeedMode;
        Serial.printf("Switched to %s mode\n",
                      useSpeedMode ? "SPEED" : "RPM");
    }
    else if (cmd.startsWith("volume ")) {
        int vol = cmd.substring(7).toInt();
        if (vol >= 0 && vol <= 255) {
            synth.setVolume(vol);
            Serial.printf("Volume set to %d\n", vol);
        } else {
            Serial.println("Volume must be 0-255");
        }
    }
    else if (cmd.startsWith("harmonics ")) {
        int harm = cmd.substring(10).toInt();
        if (harm >= 1 && harm <= 5) {
            synth.setHarmonics(harm);
            Serial.printf("Harmonics set to %d\n", harm);
        } else {
            Serial.println("Harmonics must be 1-5");
        }
    }
    else if (cmd.startsWith("mod ")) {
        float mod = cmd.substring(4).toFloat();
        if (mod >= 0.0 && mod <= 1.0) {
            synth.setModulationDepth(mod);
            Serial.printf("Modulation depth set to %.2f\n", mod);
        } else {
            Serial.println("Modulation must be 0.0-1.0");
        }
    }
    else if (cmd.startsWith("speedid ")) {
        uint32_t id = strtoul(cmd.substring(8).c_str(), NULL, 16);
        currentConfig.speed_msg_id = id;
        canReader.setConfig(currentConfig);
        Serial.printf("Speed CAN ID set to 0x%03X\n", id);
    }
    else if (cmd.startsWith("rpmid ")) {
        uint32_t id = strtoul(cmd.substring(6).c_str(), NULL, 16);
        currentConfig.rpm_msg_id = id;
        canReader.setConfig(currentConfig);
        Serial.printf("RPM CAN ID set to 0x%03X\n", id);
    }
    else if (cmd == "warp on") {
        synth.setWarpEffect(true);
        Serial.println("Warp effect enabled");
    }
    else if (cmd == "warp off") {
        synth.setWarpEffect(false);
        Serial.println("Warp effect disabled");
    }
    else if (cmd == "pulse on") {
        synth.setPulseEffect(true);
        Serial.println("Pulse effect enabled");
    }
    else if (cmd == "pulse off") {
        synth.setPulseEffect(false);
        Serial.println("Pulse effect disabled");
    }
    else if (cmd == "test sweep") {
        runTestSweep();
    }
    else if (cmd.startsWith("test hold ")) {
        float value = cmd.substring(10).toFloat();
        runTestHold(value);
    }
    else if (cmd == "test ramp") {
        runTestRamp();
    }
    else if (cmd == "test stop") {
        testMode = false;
        Serial.println("Test mode stopped");
    }
    else if (cmd == "test tone") {
        // Simple 440Hz test tone for 5 seconds at 44.1kHz
        Serial.println("Playing 440Hz test tone for 5 seconds...");
        uint32_t totalSamples = AUDIO_SAMPLE_RATE * 5;
        for (uint32_t i = 0; i < totalSamples; i++) {
            float phase = (float)i * 2.0 * 3.14159 * 440.0 / AUDIO_SAMPLE_RATE;
            float sample = sin(phase);
            int16_t output = (int16_t)(sample * 16000.0);  // ~50% volume
            audioOut.writeSample(output);
            delayMicroseconds(audioOut.getMicrosPerSample());
        }
        Serial.println("Test tone complete");
    }
    else if (cmd == "test i2s") {
        // Test I2S output with alternating samples
        Serial.println("Testing I2S output - alternating signals");
        for (int i = 0; i < 10; i++) {
            // Send 1 second of high amplitude
            Serial.println("HIGH");
            for (int j = 0; j < AUDIO_SAMPLE_RATE; j++) {
                audioOut.writeSample(16000);  // Positive amplitude
            }
            // Send 1 second of low amplitude
            Serial.println("LOW");
            for (int j = 0; j < AUDIO_SAMPLE_RATE; j++) {
                audioOut.writeSample(-16000);  // Negative amplitude
            }
        }
        Serial.println("I2S test complete");
    }
    else {
        Serial.println("Unknown command. Type 'help' for list.");
    }
}

void printHelp() {
    Serial.println("\n=== CONFIGURATION COMMANDS ===");
    Serial.println("help           - Show this help");
    Serial.println("stats          - Show current stats");
    Serial.println("mode           - Toggle between SPEED and RPM mode");
    Serial.println("");
    Serial.println("=== AUDIO SETTINGS ===");
    Serial.println("volume <0-255> - Set output volume");
    Serial.println("harmonics <1-5> - Set number of harmonics");
    Serial.println("mod <0.0-1.0>  - Set FM modulation depth");
    Serial.println("warp on/off    - Enable/disable warp effect");
    Serial.println("pulse on/off   - Enable/disable pulse effect");
    Serial.println("");
    Serial.println("=== CAN CONFIGURATION ===");
    Serial.println("speedid <hex>  - Set speed CAN message ID (e.g., speedid 200)");
    Serial.println("rpmid <hex>    - Set RPM CAN message ID (e.g., rpmid 300)");
    Serial.println("");
    Serial.println("=== TEST MODE (No CAN bus required) ===");
    Serial.println("test sweep     - Sweep through 0-100 speed range");
    Serial.println("test hold <val> - Hold at specific speed (e.g., test hold 50)");
    Serial.println("test ramp      - Slow acceleration simulation");
    Serial.println("test tone      - Play 440Hz test tone (5 sec)");
    Serial.println("test i2s       - Test I2S output with square wave");
    Serial.println("test stop      - Stop test mode");
    Serial.println("");
    Serial.println("NOTE: Edit config.h for scale factors and byte offsets");
    Serial.println("==============================\n");
}

void runTestSweep() {
    Serial.println("Starting speed sweep test (0-100 km/h over 20 seconds)");
    Serial.println("Press any key to stop...\n");

    testMode = true;
    float speed = 0.0;

    while (testMode && speed <= 100.0) {
        synth.setSpeed(speed);

        // Generate audio samples
        for (int i = 0; i < 100; i++) {
            if (audioOut.isReady()) {
                int16_t sample = synth.getNextSample();
                audioOut.writeSample(sample);
            }
        }

        speed += 0.5;  // Increment speed

        // Check for stop command
        if (Serial.available()) {
            Serial.read();
            testMode = false;
            break;
        }

        delay(100);  // 100ms per step = 20 seconds total
    }

    synth.setSpeed(0);  // Reset to silent
    testMode = false;
    Serial.println("\nTest sweep complete");
}

void runTestHold(float value) {
    Serial.printf("Holding at %.1f km/h\n", value);
    Serial.println("Press any key to stop...\n");

    testMode = true;
    synth.setSpeed(value);

    while (testMode) {
        // Generate audio samples
        if (audioOut.isReady()) {
            int16_t sample = synth.getNextSample();
            audioOut.writeSample(sample);
        }

        // Check for stop command
        if (Serial.available()) {
            Serial.read();
            testMode = false;
            break;
        }
    }

    synth.setSpeed(0);  // Reset to silent
    testMode = false;
    Serial.println("\nTest hold stopped");
}

void runTestRamp() {
    Serial.println("Starting slow acceleration test (0-100 km/h over 60 seconds)");
    Serial.println("Press any key to stop...\n");

    testMode = true;
    float speed = 0.0;

    while (testMode && speed <= 100.0) {
        synth.setSpeed(speed);

        // Generate audio samples
        for (int i = 0; i < 200; i++) {
            if (audioOut.isReady()) {
                int16_t sample = synth.getNextSample();
                audioOut.writeSample(sample);
            }
        }

        speed += 0.17;  // Slow increment

        // Print progress every 10 km/h
        if ((int)speed % 10 == 0 && (int)(speed * 10) % 10 == 0) {
            Serial.printf("Speed: %.0f km/h\n", speed);
        }

        // Check for stop command
        if (Serial.available()) {
            Serial.read();
            testMode = false;
            break;
        }

        delay(100);
    }

    synth.setSpeed(0);  // Reset to silent
    testMode = false;
    Serial.println("\nTest ramp complete");
}
