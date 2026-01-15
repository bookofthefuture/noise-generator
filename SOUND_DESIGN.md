# Sound Design Guide

This document explains the audio synthesis approach and provides ideas for creating different sound profiles for your EV.

## Current Implementation: Futuristic Sci-Fi

The default implementation creates a futuristic, spaceship-like sound that evolves with speed.

### Core Synthesis Chain

```
Base Oscillator
    ↓
Add Harmonics (richness)
    ↓
FM Modulation (synthetic character)
    ↓
Warp Effect (high speeds)
    ↓
Pulse Effect (low speeds)
    ↓
Volume Control
    ↓
PWM Output
```

### Frequency Mapping Philosophy

**Speed to Frequency Curve**:
- Below 5 km/h: Silent (safety regulations often allow this)
- 5-20 km/h: Deep rumble (40-150 Hz) - pedestrian awareness
- 20-60 km/h: Rising tone (150-500 Hz) - dynamic acceleration feel
- 60-100+ km/h: High pitch whine (500-800 Hz) - excitement

**Why Power Curve (0.7)?**
```cpp
float curve = pow(normalizedSpeed, 0.7f);
```
- Linear mapping sounds unnatural
- Power curve emphasizes low-speed changes
- More dramatic acceleration feel
- Similar to how combustion engines sound

## Sound Profiles

Here are some alternative sound profiles you could implement:

### 1. Classic Sci-Fi (Current Default)

**Character**: Star Wars pod racer, Blade Runner spinner
**Features**:
- FM synthesis for metallic/synthetic tone
- Multiple harmonics for richness
- Warp effect for acceleration
- Pulse effect for idle

**Best For**: Urban driving, making a statement

**Tuning Tips**:
```
harmonics 3
mod 0.3
warp on
pulse on
```

### 2. Aggressive Electric Sports Car

**Character**: Formula E, high-performance electric
**Modifications Needed**:
- Increase fundamental frequency range (60-1200 Hz)
- Add noise component for "electric whine"
- Sharper frequency transitions (higher RAMP_RATE)
- More aggressive modulation

**Implementation Ideas**:
```cpp
#define MIN_FREQUENCY       60.0
#define MAX_FREQUENCY       1200.0
#define RAMP_RATE          20.0     // Faster response
#define MODULATION_DEPTH    0.5     // More aggressive
```

**Best For**: Sport mode, enthusiast drivers

### 3. Subtle Safety Tone

**Character**: Minimal, just for pedestrian awareness
**Modifications Needed**:
- Narrow frequency range (60-200 Hz)
- Pure sine wave (numHarmonics = 1)
- No effects
- Lower volume

**Implementation Ideas**:
```cpp
#define MIN_FREQUENCY       60.0
#define MAX_FREQUENCY       200.0
#define NUM_HARMONICS       1
#define DEFAULT_VOLUME      120     // Quieter
```

**Serial Config**:
```
harmonics 1
mod 0.0
warp off
pulse off
volume 120
```

**Best For**: Quiet neighborhoods, stealth mode

### 4. Jetson's Flying Car

**Character**: Retro-futuristic, 1960s vision of the future
**Modifications Needed**:
- Add vibrato (slow frequency modulation)
- Warbling effect
- Smoother, rounder harmonics

**Implementation Ideas**:
- Add LFO to fundamental frequency
- Use triangle/square waves instead of sine
- Implement chorus effect

### 5. Electric Motor Simulation

**Character**: Realistic electric motor sound
**Modifications Needed**:
- Map RPM more directly to frequency
- Add mechanical harmonics at specific ratios
- Simulate gear whine at higher harmonics
- Add subtle noise component

**Implementation Ideas**:
```cpp
// Harmonics at typical motor/gearbox ratios
float motorHarmonics[] = {1.0, 2.3, 3.7, 5.2, 7.1};
// Add white noise at ~5% amplitude
```

### 6. Tron Light Cycle

**Character**: Pure digital, synthetic, iconic
**Modifications Needed**:
- Square or triangle waves
- Digital-sounding modulation
- Bit crushing for lo-fi digital effect
- Rhythmic patterns

**Implementation Ideas**:
- Replace sine with square wave
- Add bit reduction (6-bit instead of 8-bit)
- Implement arpeggiator pattern

## Advanced Synthesis Techniques

### Wavetable Synthesis

Instead of pure sine waves, use stored waveforms:

```cpp
// Store wavetable in flash
const uint8_t PROGMEM wavetable[256] = { /* pre-computed waveform */ };

uint8_t getWavetableSample(float phase) {
    uint8_t index = (uint8_t)(phase * 256.0 / TWO_PI);
    return pgm_read_byte(&wavetable[index]);
}
```

**Benefits**:
- Rich, complex timbres
- Lower CPU usage than computing sine
- Can create any sound character

### Filter Sweeps

Add a resonant filter that sweeps with speed:

```cpp
class ResonantFilter {
    float cutoff_;
    float resonance_;
    float z1_, z2_;  // Filter state

    float process(float input) {
        // Implement 2-pole resonant filter
        // Cutoff frequency varies with speed
    }
};
```

**Use Cases**:
- Wah-wah effect
- Resonant sweeps
- Formant-like sounds

### Granular Synthesis

Play tiny grains of sound with varying parameters:

```cpp
struct Grain {
    float phase;
    float frequency;
    float amplitude;
    uint16_t duration;
};
```

**Use Cases**:
- Textured, evolving sounds
- Cloud-like ambient tones
- Glitchy digital effects

### Physical Modeling

Simulate actual physical systems:

```cpp
// Karplus-Strong algorithm for string-like sounds
class StringModel {
    float buffer[256];
    uint16_t position;

    float process() {
        // Circular buffer with decay
        float output = buffer[position];
        buffer[position] = (output + buffer[(position + 1) % 256]) * 0.498;
        position = (position + 1) % 256;
        return output;
    }
};
```

## Multi-Mode Implementation

Create a system with multiple selectable sound profiles:

```cpp
enum SoundProfile {
    PROFILE_SCIFI,
    PROFILE_SPORTS,
    PROFILE_SUBTLE,
    PROFILE_RETRO,
    PROFILE_REALISTIC
};

class MultiModeSynth {
    SoundProfile currentProfile_;

    void setProfile(SoundProfile profile) {
        currentProfile_ = profile;
        configureForProfile();
    }

    void configureForProfile() {
        switch(currentProfile_) {
            case PROFILE_SCIFI:
                // Configure sci-fi parameters
                break;
            case PROFILE_SPORTS:
                // Configure sports parameters
                break;
            // etc...
        }
    }
};
```

**Implementation Ideas**:
- Store profiles in EEPROM/flash
- Switch via serial command or button
- Smooth crossfade between profiles

## Context-Aware Sound

Adapt sound based on driving context:

```cpp
enum DrivingContext {
    CONTEXT_PARKING,    // Very low speed, tight spaces
    CONTEXT_URBAN,      // City driving
    CONTEXT_HIGHWAY,    // High speed cruising
    CONTEXT_SPORT       // Aggressive driving
};

DrivingContext detectContext(float speed, float acceleration) {
    if (speed < 10) return CONTEXT_PARKING;
    if (speed > 80) return CONTEXT_HIGHWAY;
    if (acceleration > 2.0) return CONTEXT_SPORT;
    return CONTEXT_URBAN;
}
```

**Adaptation Examples**:
- **Parking**: Subtle tones, lower volume
- **Urban**: Balanced, pedestrian-friendly
- **Highway**: Aerodynamic whoosh, less emphasis on pitch changes
- **Sport**: Aggressive, responsive, high energy

## Testing Without a Vehicle

For bench testing and sound design:

```cpp
// Add to main.cpp for testing mode
void testMode() {
    // Sweep through frequency range
    for (float speed = 0; speed < 120; speed += 0.1) {
        synth.setSpeed(speed);

        if (audioOut.isReady()) {
            uint8_t sample = synth.getNextSample();
            audioOut.writeSample(sample);
        }

        delay(10);  // 10ms per step = ~20 second sweep
    }
}
```

Activate via serial command:
```
test sweep    # Sweep through entire range
test hold 50  # Hold at 50 km/h
test ramp     # Slow acceleration sim
```

## Sound Design Tips

### 1. Start Simple
- Begin with pure sine wave
- Add one effect at a time
- Understand each contribution

### 2. Reference Real Sounds
- Listen to Formula E videos
- Study movie sound effects
- Analyze existing EV sounds (BMW i8, Porsche Taycan)

### 3. Consider Context
- **Urban**: Clear, informative, not annoying
- **Highway**: Can be exciting, less critical for safety
- **Parking**: Subtle but present

### 4. Balance Complexity vs CPU
- More harmonics = richer sound but more CPU
- Complex modulation = interesting but processing cost
- Profile your code with different settings

### 5. Iterate with Real Testing
- Bench testing only goes so far
- Test in actual vehicle conditions
- Get feedback from passengers and pedestrians

## Recommended Parameters by Use Case

### Daily Driver (Balanced)
```
MIN_FREQUENCY: 40 Hz
MAX_FREQUENCY: 600 Hz
NUM_HARMONICS: 3
MODULATION_DEPTH: 0.2
VOLUME: 180
WARP: on
PULSE: on
```

### Sport Mode (Aggressive)
```
MIN_FREQUENCY: 80 Hz
MAX_FREQUENCY: 1000 Hz
NUM_HARMONICS: 4
MODULATION_DEPTH: 0.5
VOLUME: 220
WARP: on
PULSE: off
```

### Stealth Mode (Minimal)
```
MIN_FREQUENCY: 60 Hz
MAX_FREQUENCY: 150 Hz
NUM_HARMONICS: 1
MODULATION_DEPTH: 0.0
VOLUME: 100
WARP: off
PULSE: off
```

### Show Mode (Maximum Drama)
```
MIN_FREQUENCY: 40 Hz
MAX_FREQUENCY: 1200 Hz
NUM_HARMONICS: 5
MODULATION_DEPTH: 0.6
VOLUME: 255
WARP: on
PULSE: on
```

## Next Steps

1. **Experiment**: Try different parameter combinations
2. **Record**: Capture audio for offline analysis
3. **Share**: Document your favorite profiles
4. **Contribute**: Submit new synthesis algorithms to the project

Remember: The goal is a sound that's functional (pedestrian safety), pleasant (not annoying), and fun (makes you smile when you drive).

## Resources

- **FM Synthesis Theory**: Look up Yamaha DX7 documentation
- **Audio DSP**: "Designing Sound" by Andy Farnell
- **Vehicle Sound Design**: Search for "electric vehicle sound design" research papers
- **Tools**: Audacity, Sonic Visualizer for analyzing recorded sounds

---

**Happy sound designing!**
