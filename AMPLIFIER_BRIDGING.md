# PAM8403 Bridging Guide

## Why Bridge the Amplifier?

**Normal Stereo Mode**:
- 2 channels (L and R)
- ~3W per channel at 5V into 4Ω
- Each channel drives one speaker terminal to ground

**Bridged Mono Mode (BTL - Bridge-Tied Load)**:
- Combines both channels
- ~5-6W output at 5V into 4Ω or 8Ω
- Speaker connected between the two channel outputs
- Voltage swing doubles (output voltage is differential)

For a noise generator, we only need mono, so bridging makes sense for louder output.

## PAM8403 Module Types

There are two common PAM8403 module types:

### Type 1: Standard Module (Most Common)
- Two separate input terminals (L and R)
- Two separate output terminals (L and R)
- Each with + and - connections

### Type 2: Module with PBTL Mode
- Some modules have a PBTL (Pseudo Bridge-Tied Load) jumper or switch
- If your module has this, bridging is easy - just enable the jumper

## Bridging Method 1: Simple Parallel Input (Recommended)

This is the easiest and most common method.

### Wiring

```
ESP32 GPIO25 ──[RC Filter]──┬──> PAM8403 L input
                             └──> PAM8403 R input

PAM8403 L+ ──┐
             ├──> Speaker
PAM8403 R- ──┘

PAM8403 L- ──> Not connected
PAM8403 R+ ──> Not connected
```

### Detailed Connections

1. **Input**: Connect the same audio signal to BOTH L and R inputs
   - Both channels receive identical signal

2. **Output**: Connect speaker between L+ and R-
   - L+ goes to speaker positive (+)
   - R- goes to speaker negative (-)
   - Leave L- and R+ unconnected

3. **Ground**: Make sure all grounds are common
   - Audio ground
   - PAM8403 ground
   - ESP32 ground

### Why This Works

- Left channel outputs: positive voltage swing on L+, L- at reference
- Right channel outputs: positive voltage swing on R+, R- at reference
- Since both receive the same input, they swing in phase
- Speaker sees the sum of both amplitudes
- Result: ~2x voltage = ~4x power (in practice ~2x due to losses)

## Bridging Method 2: True BTL (Advanced)

Some PAM8403 chips/modules support true BTL mode where one channel inverts the signal.

### Check Your Module

Look for:
- A jumper labeled "PBTL" or "BTL"
- A solder bridge labeled "MONO" or "BRIDGE"
- Datasheet or module markings indicating BTL support

### If BTL Mode Available

1. **Enable BTL mode**:
   - Close the PBTL jumper or solder bridge
   - OR connect the BTL pin to VDD (check your module's schematic)

2. **Wiring**:
   ```
   ESP32 GPIO25 ──[RC Filter]──> PAM8403 input (L or designated BTL input)

   PAM8403 L+ ──┐
                ├──> Speaker
   PAM8403 R+ ──┘
   ```

3. **In BTL mode**:
   - L+ outputs positive signal
   - R+ outputs inverted (negative) signal
   - Speaker sees full differential swing
   - Maximum power output

## Practical Implementation for Your Project

### Current Circuit (from HARDWARE_DESIGN.md)

```
ESP32 GPIO25 (PWM)
    ↓
[1.6kΩ resistor] + [100nF cap]  ← First RC filter stage
    ↓
[10kΩ resistor] + [10µF cap]    ← Second RC filter stage
    ↓
[10kΩ volume pot (optional)]
    ↓
[10µF DC blocking cap]
    ↓
PAM8403 input
```

### Modified for Bridged Operation

```
ESP32 GPIO25 (PWM)
    ↓
[1.6kΩ resistor] + [100nF cap]  ← First RC filter stage
    ↓
[10kΩ resistor] + [10µF cap]    ← Second RC filter stage
    ↓
[10kΩ volume pot (optional)]
    ↓
           ┌─[10µF DC blocking cap]──> PAM8403 L input
           │
           └─[10µF DC blocking cap]──> PAM8403 R input

PAM8403 L+ ──────> Speaker + (red)
PAM8403 R- ──────> Speaker - (black)

[L- and R+ not connected]
```

### Component Notes

1. **Two DC blocking caps needed**: One for each input (L and R)
   - Both should be 10µF or larger
   - Electrolytic or ceramic
   - Properly polarized if electrolytic

2. **Input resistor (optional)**:
   - Can add 1kΩ resistor in series with each input for protection
   - Helps prevent oscillation in some cases

3. **Speaker impedance**:
   - 4Ω speaker: ~5-6W output
   - 8Ω speaker: ~3-4W output (but cleaner, less stress on amp)

## Testing Bridged Configuration

### Step 1: Verify Wiring
- Check that both inputs receive the same signal
- Confirm speaker connects L+ to R-
- Verify no shorts between channels

### Step 2: Power On Test
- Start with volume at minimum
- Power on - should be silent or very quiet
- No smoke, no unusual heat

### Step 3: Audio Test
```cpp
// Add to main.cpp for testing
void testBridgedAmp() {
    Serial.println("Testing bridged amp with 440Hz tone...");

    // Generate 440Hz test tone for 5 seconds
    for (uint32_t i = 0; i < 22050 * 5; i++) {
        if (audioOut.isReady()) {
            float phase = (float)i * 2.0 * PI * 440.0 / 22050.0;
            float sample = sin(phase);
            uint8_t output = (uint8_t)((sample + 1.0) * 127.5);
            audioOut.writeSample(output);
        }
    }

    Serial.println("Test complete");
}

// Add to handleSerialCommands()
else if (cmd == "testamp") {
    testBridgedAmp();
}
```

### Step 4: Verify Output
- Should hear clear 440Hz tone (musical note A4)
- No distortion at moderate volume
- Clean start and stop (no pops)

### Step 5: Power Measurement
- Measure current draw from 5V supply
- At moderate volume: 200-500mA typical
- At high volume: 500-1000mA typical
- If higher, check for shorts or problems

## Troubleshooting Bridged Mode

### No Sound
- **Check**: Both inputs connected and receiving signal?
- **Check**: Speaker connected between L+ and R- (not L+ and L-)?
- **Check**: Volume pot not at zero?
- **Check**: DC blocking caps properly oriented?

### Distorted Sound
- **Cause**: Insufficient power supply
  - **Fix**: Ensure buck converter can supply 1A+
- **Cause**: Clipping (volume too high)
  - **Fix**: Reduce volume in software or hardware pot
- **Cause**: Speaker impedance too low
  - **Fix**: Use 8Ω instead of 4Ω speaker

### One Channel Only
- **Check**: Second input actually connected?
- **Check**: Second DC blocking cap installed?
- **Check**: Solder joints on both inputs?

### Excessive Heat
- **Cause**: Short circuit or impedance too low
  - **Check**: Speaker impedance (should be 4Ω or 8Ω)
  - **Check**: No shorts between outputs
- **Cause**: Continuous high volume
  - **Fix**: Add heatsink to PAM8403 chip
  - **Fix**: Reduce default volume

### Oscillation/Squealing
- **Cause**: Layout or grounding issues
  - **Fix**: Add 100µF cap close to PAM8403 VDD
  - **Fix**: Add 100nF ceramic cap close to chip
  - **Fix**: Shorten speaker wires
  - **Fix**: Add ferrite bead on speaker wires

## Alternative: Use Only One Channel

If bridging causes issues, you can use just one channel:

```
ESP32 GPIO25 ──[RC Filter]──> PAM8403 L input only

PAM8403 L+ ──────> Speaker +
PAM8403 L- ──────> Speaker -

R input: Ground through resistor (10kΩ to GND)
```

**Pros**:
- Simpler wiring
- Fewer potential issues
- Still provides ~3W (adequate for pedestrian warning)

**Cons**:
- Half the power output
- May need to increase volume setting in software

## Recommended Configuration

For best results with your noise generator:

1. **Use bridged mode** (Method 1 - parallel inputs)
2. **8Ω speaker** (cleaner sound, less stress)
3. **Add bulk capacitor** (100µF) close to PAM8403
4. **Use DC blocking caps** (10µF) on both inputs
5. **Start with moderate volume** (180/255 in software)
6. **Keep speaker wires short** (<30cm if possible)

This gives you ~4W output, which is plenty for pedestrian warning while staying reliable and clean.

## Schematic Diagram

```
                              ┌─────────────────────┐
ESP32                         │   SN65HVD230        │
GPIO16 ─────────────────────> │ RX      CANH/CANL   │ ─> To Vehicle CAN
GPIO17 <───────────────────── │ TX                  │
                              └─────────────────────┘

ESP32                    RC Filter                  PAM8403
GPIO25 ─> [1.6k]─┬─[100n]─> [10k]─┬─[10µ]─> ─┬─[10µ]─> L_IN ──> L+ ──┐
              GND│               GND│           │                        │
                                                └─[10µ]─> R_IN ──> R- ──┤
                                                                          │
                                                          Speaker 4Ω/8Ω  │
                                                                          │
                                                            [Leave NC] L- │
                                                            [Leave NC] R+ │
                                                                         GND

Buck Converter (12V to 5V)
Vehicle 12V ──> [LM2596] ──> 5V ──┬──> ESP32
                                  └──> PAM8403
```

## Summary

**For your EV noise generator**:
- Bridge the PAM8403 using parallel input method (simplest and most reliable)
- Connect speaker between L+ and R-
- Use two 10µF DC blocking caps (one per channel input)
- Expect ~5W output with 4Ω speaker or ~4W with 8Ω speaker
- This is plenty loud for pedestrian safety

The code doesn't need any changes - the ESP32 just sends audio to GPIO25, and the bridged amp configuration handles the rest in hardware.
