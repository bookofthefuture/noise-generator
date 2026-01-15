# EV Noise Generator

A DIY noise generator for electric vehicles that creates futuristic sci-fi sounds based on vehicle speed or motor RPM via CAN bus. Designed for pedestrian safety and making your EV sound awesome.

## Features

- Real-time audio synthesis based on CAN bus data (speed or RPM)
- Futuristic sci-fi sound design with:
  - Multiple harmonics for rich sound texture
  - FM modulation for synthetic character
  - "Warp drive" effect at high speeds
  - Rhythmic pulse effect at low speeds
- Configurable CAN message IDs and scaling factors
- Serial interface for real-time tuning
- Toggle between speed-based and RPM-based modes
- Low cost (~$20 in components)

## Hardware Requirements

### Core Components
- ESP32-WROOM-32 development board
- SN65HVD230 CAN transceiver board
- LM2596 buck converter module (12V to 5V)
- PAM8403 audio amplifier module
- 4Ω 5W speaker (weatherproof recommended)
- Passive components (resistors, capacitors - see BOM in HARDWARE_DESIGN.md)

### Connections

```
Vehicle 12V ──[Fuse]──> Buck Converter ──> 5V rail
                                           ├─> ESP32
                                           └─> PAM8403

CAN Bus ──> SN65HVD230 ──> ESP32 (GPIO16/17)

ESP32 GPIO25 ──[RC Filter]──> PAM8403 Input ──> Speaker
```

See `HARDWARE_DESIGN.md` for detailed schematics, PCB layout considerations, and complete BOM.

## Software Setup

### Prerequisites

1. Install [PlatformIO](https://platformio.org/)
   - Via VS Code extension, or
   - Via command line: `pip install platformio`

2. Clone this repository:
   ```bash
   git clone <your-repo-url>
   cd noise-generator
   ```

### Configuration

Before building, you MUST configure the CAN message IDs for your vehicle:

1. Open `include/config.h`

2. Update the `DEFAULT_CAN_CONFIG` structure with your vehicle's CAN message IDs:
   ```cpp
   const CANConfig DEFAULT_CAN_CONFIG = {
       .speed_msg_id = 0x200,          // Your speed message ID
       .speed_byte_offset = 0,         // Byte offset in message
       .speed_scale_factor = 0.01,     // Scale factor to km/h

       .rpm_msg_id = 0x300,            // Your RPM message ID
       .rpm_byte_offset = 0,           // Byte offset in message
       .rpm_scale_factor = 1.0,        // Scale factor to actual RPM

       .use_speed_mode = true          // Start in speed mode
   };
   ```

3. Adjust other parameters as needed:
   - `CAN_SPEED` - CAN bus baud rate (typically 500000)
   - `AUDIO_SAMPLE_RATE` - Audio quality vs CPU load tradeoff
   - `MIN_FREQUENCY` / `MAX_FREQUENCY` - Sound frequency range
   - `DEFAULT_VOLUME` - Initial volume (0-255)

### Finding Your CAN Message IDs

If you don't know your vehicle's CAN message IDs:

1. Build and upload the firmware
2. Connect a serial monitor at 115200 baud
3. Watch the raw CAN messages as you drive
4. Identify which message IDs change with speed/RPM
5. Update `config.h` with the correct IDs

Alternatively, use a CAN bus analyzer tool to reverse engineer your vehicle's CAN protocol.

### Building and Uploading

1. Connect your ESP32 via USB

2. Build and upload:
   ```bash
   pio run --target upload
   ```

3. Open serial monitor to see status:
   ```bash
   pio device monitor
   ```

## Usage

### Basic Operation

1. Power the device from vehicle 12V
2. Connect CAN bus to your vehicle's CAN network
3. Mount speaker in appropriate location
4. The device will automatically start generating sound based on speed/RPM

### Mode Switching

- Press the BOOT button (GPIO0) to toggle between SPEED and RPM modes
- Current mode is displayed in serial output

### Serial Commands

Connect via serial (115200 baud) for configuration and tuning:

| Command | Description |
|---------|-------------|
| `help` | Show all commands |
| `stats` | Show current stats and values |
| `mode` | Toggle between SPEED and RPM mode |
| `volume <0-255>` | Set output volume |
| `harmonics <1-5>` | Set number of harmonics |
| `mod <0.0-1.0>` | Set FM modulation depth |
| `warp on/off` | Enable/disable warp effect |
| `pulse on/off` | Enable/disable pulse effect |
| `speedid <hex>` | Set speed CAN message ID |
| `rpmid <hex>` | Set RPM CAN message ID |

### Examples

```
volume 200          # Set to ~78% volume
harmonics 4         # More complex sound
mod 0.5             # More aggressive modulation
warp off            # Disable high-speed warp effect
speedid 201         # Change speed message ID to 0x201
```

## Sound Design

The synthesizer creates futuristic sci-fi sounds using several techniques:

### Frequency Mapping
- Speed/RPM is mapped to fundamental frequency (40-800 Hz by default)
- Uses power curve for more natural feel
- Smooth ramping prevents clicks

### Harmonics
- Multiple harmonic overtones (configurable 1-5)
- Decreasing amplitude for natural timbre
- Creates richness and complexity

### FM Modulation
- Frequency modulation for synthetic character
- Modulation rate increases with speed (3-10 Hz)
- Adjustable depth for subtle to aggressive sounds

### Effects

**Warp Effect** (high speeds > 400 Hz):
- Sweeping resonant peak (0.5 Hz rate)
- Creates "warp drive" acceleration feel
- Adds movement and excitement

**Pulse Effect** (low speeds < 200 Hz):
- Rhythmic amplitude modulation (2 Hz)
- Creates "heartbeat" or "idle rumble" feel
- Makes low speeds more interesting

### Customization

All synthesis parameters can be adjusted in real-time via serial commands or by editing `config.h` and `audio_synth.cpp`.

Some ideas to try:
- Increase `MAX_FREQUENCY` for higher pitch at speed
- Add more harmonics for richer sound
- Adjust `RAMP_RATE` for faster/slower transitions
- Modify effect frequencies in `audio_synth.cpp`
- Implement additional effects (filter sweeps, noise, etc.)

## Troubleshooting

### No Sound
- Check all connections
- Verify speaker is connected and working
- Check volume setting (`volume 255` for max)
- Verify PWM output with oscilloscope
- Check RC filter components

### No CAN Data
- Verify CAN bus connections (CANH/CANL)
- Check CAN bus termination (120Ω resistor may be needed)
- Verify CAN speed matches your vehicle
- Use serial monitor to check for CAN errors
- Try different CAN message IDs

### Distorted Sound
- Reduce volume
- Check power supply (should be clean 5V)
- Add filtering capacitors
- Verify RC filter values
- Check for clipping in synthesis

### Clicks/Pops
- Reduce `RAMP_RATE` for smoother transitions
- Check for buffer underruns (increase CPU priority)
- Verify stable sample timing
- Add output capacitor for DC blocking

## Development

### Project Structure

```
noise-generator/
├── include/
│   ├── config.h          # Configuration and pin definitions
│   ├── can_reader.h      # CAN bus interface
│   ├── audio_synth.h     # Audio synthesis
│   └── audio_output.h    # PWM audio output
├── src/
│   ├── main.cpp          # Main application
│   ├── can_reader.cpp    # CAN bus implementation
│   ├── audio_synth.cpp   # Synthesis implementation
│   └── audio_output.cpp  # Audio output implementation
├── platformio.ini        # PlatformIO configuration
├── HARDWARE_DESIGN.md    # Detailed hardware documentation
└── README.md            # This file
```

### Adding New Features

Some ideas for enhancements:

1. **SD Card Sound Profiles**: Store multiple sound presets
2. **Bluetooth Configuration**: Configure via phone app
3. **Accelerometer Integration**: Add acceleration-based effects
4. **OLED Display**: Show current mode and parameters
5. **Multiple Speakers**: Directional sound effects
6. **Recording**: Capture and play back sounds
7. **Additional Synthesis**: Wavetables, granular, physical modeling

### Performance Notes

- Audio generation runs in main loop (no interrupts)
- CPU usage is low (~10% at 22kHz sample rate)
- CAN processing is non-blocking
- Frequency ramping prevents audio glitches during updates

## Safety and Legal

- **Pedestrian Safety**: This device is intended to make EVs audible to pedestrians
- **Volume Levels**: Ensure compliance with local regulations
- **Installation**: Properly secure all components
- **Electrical**: Use appropriate fuses and protection
- **Testing**: Test thoroughly before regular use

Check your local regulations regarding vehicle noise generators and pedestrian warning systems.

## License

This project is open source. Feel free to modify and distribute.

## Contributing

Contributions welcome! Some areas for improvement:

- Additional synthesis algorithms
- Better CAN auto-detection
- Web-based configuration interface
- PCB design files
- Enclosure 3D models
- Sound presets

## Acknowledgments

Built for DIY electric vehicle enthusiasts who want their silent EVs to sound like they're from the future.

## Support

For issues, questions, or contributions, please open an issue on GitHub.

---

**Have fun making your EV sound awesome!**
