#include "audio_synth.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// TWO_PI is already defined in Arduino.h for ESP32

AudioSynthesizer::AudioSynthesizer()
    : phase_(0.0f),
      targetFrequency_(MIN_FREQUENCY),
      currentFrequency_(MIN_FREQUENCY),
      phaseIncrement_(0.0f),
      modPhase_(0.0f),
      modFrequency_(5.0f),
      volume_(DEFAULT_VOLUME),
      numHarmonics_(NUM_HARMONICS),
      modulationDepth_(MODULATION_DEPTH),
      warpEffect_(true),
      pulseEffect_(true),
      warpPhase_(0.0f),
      pulsePhase_(0.0f),
      sampleRate_(AUDIO_SAMPLE_RATE),
      dt_(1.0f / AUDIO_SAMPLE_RATE) {
}

void AudioSynthesizer::begin() {
    // Initialize phase and frequency
    currentFrequency_ = MIN_FREQUENCY;
    targetFrequency_ = MIN_FREQUENCY;
    phaseIncrement_ = TWO_PI * currentFrequency_ / sampleRate_;
}

void AudioSynthesizer::setSpeed(float speed) {
    // Map speed to frequency range
    if (speed < MIN_SPEED_THRESHOLD) {
        targetFrequency_ = 0.0f;  // Silent below threshold
    } else {
        // Normalize speed to 0-1 range
        float normalizedSpeed = (speed - MIN_SPEED_THRESHOLD) /
                                (MAX_SPEED_VALUE - MIN_SPEED_THRESHOLD);
        normalizedSpeed = constrain(normalizedSpeed, 0.0f, 1.0f);

        // Map to frequency range with exponential curve for more natural feel
        // Use power curve to emphasize lower speeds
        float curve = pow(normalizedSpeed, 0.7f);
        targetFrequency_ = MIN_FREQUENCY + (MAX_FREQUENCY - MIN_FREQUENCY) * curve;

        // Adjust modulation based on speed
        modFrequency_ = 3.0f + normalizedSpeed * 7.0f;  // 3-10 Hz modulation
    }
}

void AudioSynthesizer::setRPM(float rpm) {
    // Map RPM to frequency range
    if (rpm < MIN_RPM_THRESHOLD) {
        targetFrequency_ = 0.0f;  // Silent below threshold
    } else {
        // Normalize RPM to 0-1 range
        float normalizedRPM = (rpm - MIN_RPM_THRESHOLD) /
                              (MAX_RPM_VALUE - MIN_RPM_THRESHOLD);
        normalizedRPM = constrain(normalizedRPM, 0.0f, 1.0f);

        // Map to frequency range
        float curve = pow(normalizedRPM, 0.7f);
        targetFrequency_ = MIN_FREQUENCY + (MAX_FREQUENCY - MIN_FREQUENCY) * curve;

        // Adjust modulation based on RPM
        modFrequency_ = 3.0f + normalizedRPM * 7.0f;
    }
}

int16_t AudioSynthesizer::getNextSample() {
    // Update frequency with smooth ramping
    updateFrequency();

    // Generate base oscillator
    float signal = generateOscillator();

    // Add harmonics
    signal = applyHarmonics(signal);

    // Apply FM modulation for sci-fi texture
    signal = applyModulation(signal);

    // Apply warp effect at higher frequencies
    if (warpEffect_ && currentFrequency_ > 400.0f) {
        signal = applyWarpEffect(signal);
    }

    // Apply pulse effect at lower frequencies
    if (pulseEffect_ && currentFrequency_ < 200.0f && currentFrequency_ > 0.0f) {
        signal = applyPulseEffect(signal);
    }

    // Convert to 16-bit signed sample
    return floatToSample(signal);
}

void AudioSynthesizer::setVolume(uint8_t volume) {
    volume_ = volume;
}

uint8_t AudioSynthesizer::getVolume() {
    return volume_;
}

void AudioSynthesizer::setHarmonics(uint8_t numHarmonics) {
    numHarmonics_ = constrain(numHarmonics, 1, 5);
}

void AudioSynthesizer::setModulationDepth(float depth) {
    modulationDepth_ = constrain(depth, 0.0f, 1.0f);
}

void AudioSynthesizer::setWarpEffect(bool enable) {
    warpEffect_ = enable;
}

void AudioSynthesizer::setPulseEffect(bool enable) {
    pulseEffect_ = enable;
}

float AudioSynthesizer::generateOscillator() {
    // Generate sine wave
    float output = sin(phase_);

    // Advance phase
    phase_ += phaseIncrement_;
    if (phase_ >= TWO_PI) {
        phase_ -= TWO_PI;
    }

    return output;
}

float AudioSynthesizer::applyHarmonics(float fundamental) {
    float output = fundamental * 0.6f;  // Reduce fundamental slightly

    // Add harmonics with decreasing amplitude
    float harmPhase = phase_;
    for (uint8_t i = 2; i <= numHarmonics_ + 1; i++) {
        float amplitude = 0.4f / (float)i;  // Decreasing amplitude
        output += sin(harmPhase * i) * amplitude;
    }

    return output;
}

float AudioSynthesizer::applyModulation(float carrier) {
    // FM synthesis - modulate the carrier frequency
    float modulator = sin(modPhase_);

    // Apply modulation to create rich, inharmonic tones
    float modulated = carrier * (1.0f + modulator * modulationDepth_);

    // Advance modulation phase
    float modPhaseInc = TWO_PI * modFrequency_ / sampleRate_;
    modPhase_ += modPhaseInc;
    if (modPhase_ >= TWO_PI) {
        modPhase_ -= TWO_PI;
    }

    return modulated;
}

float AudioSynthesizer::applyWarpEffect(float signal) {
    // Create a sweeping resonance effect for high-speed "warp drive" feel
    // Use a slow LFO to create periodic sweeps
    float warpLFO = sin(warpPhase_) * 0.5f + 0.5f;  // 0 to 1

    // Create resonant peak that sweeps
    float resonantFreq = currentFrequency_ * (1.0f + warpLFO * 0.5f);
    float resonance = sin(phase_ * (resonantFreq / currentFrequency_)) * 0.3f;

    // Advance warp phase (slow sweep)
    float warpFreq = 0.5f;  // 0.5 Hz sweep
    warpPhase_ += TWO_PI * warpFreq / sampleRate_;
    if (warpPhase_ >= TWO_PI) {
        warpPhase_ -= TWO_PI;
    }

    return signal + resonance;
}

float AudioSynthesizer::applyPulseEffect(float signal) {
    // Create rhythmic pulsing at low speeds for "idle" feel
    float pulseLFO = sin(pulsePhase_) * 0.5f + 0.5f;  // 0 to 1

    // Apply amplitude modulation
    signal *= 0.7f + pulseLFO * 0.3f;  // Pulse between 70% and 100%

    // Advance pulse phase (heartbeat-like rhythm)
    float pulseFreq = 2.0f;  // 2 Hz pulse
    pulsePhase_ += TWO_PI * pulseFreq / sampleRate_;
    if (pulsePhase_ >= TWO_PI) {
        pulsePhase_ -= TWO_PI;
    }

    return signal;
}

int16_t AudioSynthesizer::floatToSample(float signal) {
    // Clamp signal to -1.0 to 1.0
    signal = constrain(signal, -1.0f, 1.0f);

    // Apply volume
    signal *= (volume_ / 255.0f);

    // Convert to 16-bit signed range (-32768 to 32767)
    int32_t sample = (int32_t)(signal * 32767.0f);
    return constrain(sample, -32768, 32767);
}

void AudioSynthesizer::updateFrequency() {
    // Smooth frequency transitions to avoid clicks
    float maxChange = RAMP_RATE * dt_;

    if (abs(currentFrequency_ - targetFrequency_) < maxChange) {
        currentFrequency_ = targetFrequency_;
    } else if (currentFrequency_ < targetFrequency_) {
        currentFrequency_ += maxChange;
    } else {
        currentFrequency_ -= maxChange;
    }

    // Update phase increment
    phaseIncrement_ = TWO_PI * currentFrequency_ / sampleRate_;
}
