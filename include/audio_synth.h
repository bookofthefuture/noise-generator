#ifndef AUDIO_SYNTH_H
#define AUDIO_SYNTH_H

#include <Arduino.h>
#include "config.h"

// Synthesizer for generating sci-fi vehicle sounds
class AudioSynthesizer {
public:
    AudioSynthesizer();

    // Initialize the synthesizer
    void begin();

    // Update the target frequency based on vehicle speed/RPM
    void setSpeed(float speed);      // Set speed in km/h (or mph)
    void setRPM(float rpm);          // Set RPM

    // Generate the next audio sample (16-bit signed output for I2S)
    int16_t getNextSample();

    // Volume control (0-255)
    void setVolume(uint8_t volume);
    uint8_t getVolume();

    // Sound design parameters
    void setHarmonics(uint8_t numHarmonics);
    void setModulationDepth(float depth);

    // Enable/disable various effects
    void setWarpEffect(bool enable);     // High-speed "warp drive" effect
    void setPulseEffect(bool enable);    // Rhythmic pulse at low speeds

private:
    // Oscillator state
    float phase_;                   // Main oscillator phase (0 to 2*PI)
    float targetFrequency_;         // Target frequency (Hz)
    float currentFrequency_;        // Current frequency (smoothed)
    float phaseIncrement_;          // Phase increment per sample

    // Modulation oscillator
    float modPhase_;                // Modulation phase
    float modFrequency_;            // Modulation frequency

    // Parameters
    uint8_t volume_;
    uint8_t numHarmonics_;
    float modulationDepth_;
    bool warpEffect_;
    bool pulseEffect_;

    // Effect state
    float warpPhase_;               // Phase for warp effect
    float pulsePhase_;              // Phase for pulse effect

    // Sample rate
    uint32_t sampleRate_;
    float dt_;                      // Time per sample (1/sampleRate)

    // Internal synthesis functions
    float generateOscillator();
    float applyHarmonics(float fundamental);
    float applyModulation(float carrier);
    float applyWarpEffect(float signal);
    float applyPulseEffect(float signal);
    int16_t floatToSample(float signal);

    // Smooth frequency transitions
    void updateFrequency();
};

#endif // AUDIO_SYNTH_H
