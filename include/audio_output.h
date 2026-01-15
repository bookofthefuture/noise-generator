#ifndef AUDIO_OUTPUT_H
#define AUDIO_OUTPUT_H

#include <Arduino.h>
#include "config.h"
#include "driver/i2s.h"

// Audio output using I2S for PCM5102 DAC
class AudioOutput {
public:
    AudioOutput();

    // Initialize I2S audio output
    bool begin();

    // Write a sample to output (16-bit signed, mono - duplicated to stereo)
    void writeSample(int16_t sample);

    // Write multiple samples at once (more efficient for I2S DMA)
    void writeSamples(int16_t* samples, size_t count);

    // Check if ready for next sample (always true for I2S with DMA)
    bool isReady();

    // Get microseconds per sample (for timing loops)
    uint32_t getMicrosPerSample();

    // Stop audio output
    void stop();

private:
    uint32_t sampleRate_;
    uint32_t microsPerSample_;
    bool initialized_;

    // I2S buffer for stereo output (left + right channels)
    int16_t stereoBuffer_[2];
};

#endif // AUDIO_OUTPUT_H
