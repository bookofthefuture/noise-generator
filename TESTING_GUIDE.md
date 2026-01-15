# Testing and Calibration Guide

This guide covers bench testing, vehicle installation, CAN bus analysis, and calibration procedures.

## Bench Testing (No Vehicle Required)

### Phase 1: Power Supply Test

**Objective**: Verify power supply and basic operation

1. **Setup**:
   - Connect 12V power supply (or use car battery)
   - Connect buck converter output to ESP32
   - Do NOT connect to vehicle CAN bus yet
   - Connect serial monitor (115200 baud)

2. **Expected Output**:
   ```
   =================================
   EV Noise Generator
   =================================

   Initializing CAN bus...
   CAN bus initialized at 500000 bps
   Initializing audio synthesizer...
   Initializing audio output...
   Audio output initialized on pin 25
   Sample rate: 22050 Hz, PWM freq: 80000 Hz

   System ready!
   ```

3. **Verify**:
   - Status LED blinks (fast = no CAN data, expected at this point)
   - Serial output appears
   - ESP32 is stable (no resets)

### Phase 2: Audio Output Test

**Objective**: Verify audio path without CAN bus

1. **Add Test Mode to main.cpp**:
   ```cpp
   // Add to handleSerialCommands()
   else if (cmd == "test") {
       Serial.println("Starting audio test...");
       for (int i = 0; i < 100; i++) {
           synth.setSpeed(i);
           delay(100);
       }
       Serial.println("Test complete");
   }
   ```

2. **Connect Audio**:
   - Connect speaker to PAM8403 output
   - Ensure PAM8403 is powered
   - Set volume pot on PAM8403 to mid-position

3. **Run Test**:
   ```
   test
   ```

4. **Expected Result**:
   - Sound starts as low rumble
   - Pitch rises smoothly
   - No clicks, pops, or distortion
   - Clear, clean audio

5. **Troubleshooting**:
   - **No sound**: Check connections, verify PWM on GPIO25 with scope
   - **Distorted**: Reduce volume, check power supply
   - **Buzzing**: Check ground connections, add filter caps
   - **Clicks**: Reduce RAMP_RATE in config.h

### Phase 3: Signal Quality Check

**Objective**: Verify PWM output quality

**Equipment Needed**:
- Oscilloscope (or cheap logic analyzer)

**Measurements**:

1. **PWM Carrier** (GPIO25 before filter):
   - Should see 80kHz square wave
   - Duty cycle varies with audio signal
   - Clean edges, no ringing

2. **After RC Filter**:
   - Should see smooth audio waveform
   - No visible 80kHz carrier
   - Amplitude varies with volume setting

3. **PAM8403 Output**:
   - Amplified audio signal
   - Check for clipping at max volume

## CAN Bus Analysis

### Finding Your CAN Message IDs

**Method 1: Serial Monitor (Simple)**

1. **Setup**:
   - Connect device to vehicle CAN bus
   - Power from vehicle 12V
   - Connect serial monitor
   - Have assistant drive vehicle

2. **Monitor Output**:
   - Watch messages in serial output
   - Note which IDs change with speed/RPM
   - Look for patterns

3. **Identify Messages**:
   - Speed typically updates every 100ms
   - RPM updates faster (every 10-50ms)
   - Values should correlate with speedometer/tachometer

**Method 2: CAN Sniffer (Advanced)**

1. **Add Sniffer Mode to main.cpp**:
   ```cpp
   // Add this function
   void snifferMode() {
       twai_message_t message;
       uint32_t lastPrint[2048] = {0};  // Track last print time per ID

       while(true) {
           if (twai_receive(&message, 1000) == ESP_OK) {
               uint32_t now = millis();

               // Print if we haven't seen this ID recently
               if (now - lastPrint[message.identifier] > 500) {
                   Serial.printf("ID: 0x%03X  Data: ", message.identifier);
                   for (int i = 0; i < message.data_length_code; i++) {
                       Serial.printf("%02X ", message.data[i]);
                   }
                   Serial.println();
                   lastPrint[message.identifier] = now;
               }
           }

           // Exit on any serial input
           if (Serial.available()) {
               Serial.read();
               break;
           }
       }
   }

   // Add to handleSerialCommands()
   else if (cmd == "sniff") {
       Serial.println("Starting CAN sniffer (press any key to stop)...");
       snifferMode();
   }
   ```

2. **Run Sniffer**:
   ```
   sniff
   ```

3. **Analysis**:
   - Park vehicle (everything stopped)
   - Note baseline messages
   - Have someone press accelerator (in park/neutral)
   - Note which IDs change with RPM
   - Drive slowly, note which IDs change with speed

**Method 3: External Tools**

Use a proper CAN analyzer:
- CANable (cheap USB-CAN adapter)
- SavvyCAN software (free, open source)
- Can parse DBC files if available for your vehicle

## Vehicle Installation

### Step 1: Location Planning

**ESP32/Electronics**:
- Inside cabin or weatherproof enclosure
- Near existing 12V power source
- Accessible for configuration/updates
- Away from high heat sources

**Speaker**:
- External mounting (under front bumper typical)
- Weatherproof enclosure
- Directed forward for pedestrian warning
- Secured against vibration

**CAN Connection**:
- Tap existing CAN bus (do NOT cut wires)
- Use proper CAN tap connectors or T-adapter
- Identify correct CAN bus (vehicles may have multiple)
- Common locations: OBD-II port, behind dashboard

### Step 2: Physical Installation

1. **Mount Electronics**:
   - Use enclosure with ventilation
   - Secure against vibration
   - Cable tie all connections

2. **Wire Power**:
   - Find switched 12V source (ignition-controlled)
   - Use 2A inline fuse
   - Connect to buck converter input
   - Verify voltage: 10-14.5V typical

3. **Connect CAN**:
   - CANH to vehicle CANH
   - CANL to vehicle CANL
   - DO NOT connect CAN ground (usually)
   - Check if termination resistor needed (typically not)

4. **Mount Speaker**:
   - Weatherproof location
   - Forward-facing
   - Secure mounting
   - Protect cable from road debris

### Step 3: Initial Testing

1. **Power On**:
   - Turn ignition to ON (engine off)
   - Check status LED
   - Connect serial monitor via USB

2. **Check CAN**:
   - Should see "CAN Messages: XXX" incrementing
   - Status LED should blink slowly (receiving data)
   - If fast blinking, check CAN connections

3. **Listen**:
   - Start vehicle
   - Should hear initial tone
   - Press accelerator (in park)
   - Tone should change

## Calibration

### Step 1: Identify Message Format

1. **Find Byte Offset**:
   - Note raw CAN message data
   - Example: `0x200: 12 34 56 78 00 00 00 00`
   - If speed is in bytes 0-1: offset = 0
   - If speed is in bytes 2-3: offset = 2

2. **Determine Byte Order**:
   - Big-endian: `0x1234` means high byte first (typical)
   - Little-endian: `0x3412` means low byte first
   - Check by comparing raw values with actual speed

3. **Find Scale Factor**:
   - Note raw value and actual speed
   - Example: Raw = 5000, Actual = 50 km/h
   - Scale factor = 50 / 5000 = 0.01

### Step 2: Configure in Code

Edit `include/config.h`:

```cpp
const CANConfig DEFAULT_CAN_CONFIG = {
    .speed_msg_id = 0x200,          // Your identified ID
    .speed_byte_offset = 0,         // Byte position
    .speed_scale_factor = 0.01,     // Calculated scale

    .rpm_msg_id = 0x316,            // Your identified ID
    .rpm_byte_offset = 2,           // Byte position
    .rpm_scale_factor = 0.25,       // Calculated scale

    .use_speed_mode = true
};
```

### Step 3: Verify Accuracy

1. **Serial Monitor Check**:
   ```
   stats
   ```
   - Compare displayed speed with actual speedometer
   - Compare displayed RPM with actual tachometer
   - Should match within 5%

2. **Adjust if Needed**:
   - Via serial (temporary):
     ```
     speedid 200
     ```
   - Or edit config.h and rebuild (permanent)

### Step 4: Tune Audio Response

1. **Test Volume Levels**:
   - Start at default volume (180)
   - Test at various speeds
   - Adjust for comfort and safety
   ```
   volume 200
   ```

2. **Tune Frequency Range**:
   - Current: 40-800 Hz
   - Too deep? Increase MIN_FREQUENCY
   - Too shrill? Decrease MAX_FREQUENCY
   - Edit config.h and rebuild

3. **Adjust Effects**:
   - Try different harmonic counts:
     ```
     harmonics 2    # Simpler, purer
     harmonics 5    # More complex, richer
     ```
   - Adjust modulation:
     ```
     mod 0.1        # Subtle
     mod 0.5        # Aggressive
     ```

4. **Test Drive**:
   - Parking lot first (low speed)
   - Verify pedestrian audibility
   - Test acceleration response
   - Highway testing (if safe)

## Common Issues and Solutions

### Issue: Sound Lags Behind Speed Changes

**Cause**: RAMP_RATE too low or CAN update rate slow

**Solutions**:
- Increase RAMP_RATE in config.h
- Check CAN message frequency
- Reduce smoothing if implemented

### Issue: Sound Cuts Out at Certain Speeds

**Cause**: CAN message not received or parsed incorrectly

**Solutions**:
- Check if message ID changes at different speeds
- Verify byte offset and scale factor
- Watch serial output during cutout

### Issue: Constant Tone, Doesn't Change

**Cause**: Not receiving correct CAN messages

**Solutions**:
- Verify message ID is correct
- Check use_speed_mode setting
- Try opposite mode (speed vs RPM)
- Check serial stats for current values

### Issue: Distortion at High Volume

**Cause**: Clipping or power supply issues

**Solutions**:
- Reduce volume setting
- Check buck converter output (should be stable 5V)
- Add bulk capacitors
- Reduce modulation depth

### Issue: Buzzing or Hum

**Cause**: Ground loops or power supply noise

**Solutions**:
- Check all ground connections
- Add filter capacitors on 5V rail (100µF + 100nF)
- Isolate audio ground from digital ground
- Use shielded cable for speaker

## Performance Validation

### Audio Quality Checklist
- [ ] No audible 80kHz PWM carrier
- [ ] No clicks or pops during transitions
- [ ] Smooth frequency sweeps
- [ ] No distortion at max volume
- [ ] Adequate output level

### CAN Bus Checklist
- [ ] Receiving messages continuously
- [ ] Speed/RPM values match vehicle instruments
- [ ] No CAN bus errors in stats
- [ ] Updates are responsive (<100ms lag)
- [ ] Works across full speed/RPM range

### System Integration Checklist
- [ ] Powers on with vehicle ignition
- [ ] Automatic operation (no user intervention needed)
- [ ] Mode switching works (if implemented)
- [ ] Status LED indicates correct operation
- [ ] No interference with vehicle systems

## Data Logging for Analysis

Add this to collect calibration data:

```cpp
// Add to handleSerialCommands()
else if (cmd == "log") {
    Serial.println("Starting data log (10 seconds)...");
    for (int i = 0; i < 100; i++) {
        Serial.printf("%u,%.1f,%.0f\n",
                      millis(),
                      canReader.getCurrentSpeed(),
                      canReader.getCurrentRPM());
        delay(100);
    }
    Serial.println("Log complete");
}
```

Use this to verify:
- Message update rates
- Value consistency
- Correlation with actual vehicle data

## Safety Notes

- **Test in safe environment first** (parking lot, private road)
- **Verify no interference** with vehicle electronics
- **Check volume levels** don't violate noise ordinances
- **Ensure secure mounting** of all components
- **Don't compromise vehicle safety systems**
- **Follow local regulations** for vehicle modifications

## Final Acceptance Test

Before considering installation complete:

1. **Static Test** (vehicle stationary):
   - Powers on automatically
   - Status LED indicates proper operation
   - No unusual noises or behavior

2. **Low Speed Test** (parking lot):
   - Sound activates above minimum threshold
   - Pitch correlates with speed
   - Pedestrians can hear it clearly
   - No interference with vehicle operation

3. **Full Range Test** (road test):
   - Smooth operation across all speeds
   - Responsive to acceleration/deceleration
   - No dropouts or glitches
   - Acceptable volume at all speeds

4. **Endurance Test** (30+ minute drive):
   - No overheating
   - Consistent performance
   - No degradation over time
   - All connections remain secure

## Next Steps

Once calibrated:
1. Document your configuration
2. Consider contributing vehicle-specific settings to project
3. Experiment with different sound profiles
4. Share your experience with the community

---

**Drive safe and sound!**
