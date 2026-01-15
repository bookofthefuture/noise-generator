#include "audio_output.h"

AudioOutput::AudioOutput()
    : sampleRate_(AUDIO_SAMPLE_RATE),
      microsPerSample_(1000000 / AUDIO_SAMPLE_RATE),
      initialized_(false) {
}

bool AudioOutput::begin() {
    // Configure I2S driver
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = sampleRate_,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,  // Stereo
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 64,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };

    // Configure I2S pins
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_BCK_PIN,
        .ws_io_num = I2S_WS_PIN,
        .data_out_num = I2S_DATA_PIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    // Install and configure I2S driver
    esp_err_t result = i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    if (result != ESP_OK) {
        Serial.printf("ERROR: Failed to install I2S driver: %d\n", result);
        return false;
    }

    result = i2s_set_pin(I2S_PORT, &pin_config);
    if (result != ESP_OK) {
        Serial.printf("ERROR: Failed to set I2S pins: %d\n", result);
        i2s_driver_uninstall(I2S_PORT);
        return false;
    }

    // Clear I2S buffers
    i2s_zero_dma_buffer(I2S_PORT);

    initialized_ = true;

    Serial.printf("I2S audio output initialized\n");
    Serial.printf("Sample rate: %d Hz, 16-bit stereo\n", sampleRate_);
    Serial.printf("I2S pins - BCK: %d, WS: %d, DATA: %d\n",
                  I2S_BCK_PIN, I2S_WS_PIN, I2S_DATA_PIN);

    return true;
}

void AudioOutput::writeSample(int16_t sample) {
    if (!initialized_) {
        return;
    }

    // Duplicate mono sample to both stereo channels
    stereoBuffer_[0] = sample;  // Left
    stereoBuffer_[1] = sample;  // Right

    size_t bytes_written;
    i2s_write(I2S_PORT, stereoBuffer_, sizeof(stereoBuffer_), &bytes_written, portMAX_DELAY);
}

void AudioOutput::writeSamples(int16_t* samples, size_t count) {
    if (!initialized_ || count == 0) {
        return;
    }

    // Allocate stereo buffer on stack (reasonable for typical buffer sizes)
    // For very large counts, consider dynamic allocation
    const size_t MAX_STACK_SAMPLES = 256;
    int16_t stereoSamples[MAX_STACK_SAMPLES * 2];

    size_t samplesProcessed = 0;
    while (samplesProcessed < count) {
        size_t batchSize = min(count - samplesProcessed, MAX_STACK_SAMPLES);

        // Convert mono to stereo
        for (size_t i = 0; i < batchSize; i++) {
            stereoSamples[i * 2] = samples[samplesProcessed + i];      // Left
            stereoSamples[i * 2 + 1] = samples[samplesProcessed + i];  // Right
        }

        // Write to I2S
        size_t bytes_written;
        i2s_write(I2S_PORT, stereoSamples, batchSize * 4, &bytes_written, portMAX_DELAY);

        samplesProcessed += batchSize;
    }
}

bool AudioOutput::isReady() {
    // I2S with DMA is always ready - it handles buffering internally
    return initialized_;
}

uint32_t AudioOutput::getMicrosPerSample() {
    return microsPerSample_;
}

void AudioOutput::stop() {
    if (!initialized_) {
        return;
    }

    // Clear buffers and stop I2S
    i2s_zero_dma_buffer(I2S_PORT);
    i2s_driver_uninstall(I2S_PORT);

    initialized_ = false;
}
