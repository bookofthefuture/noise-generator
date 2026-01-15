# EV Noise Generator - Hardware Design

## Overview
Noise generator for DIY electric vehicles with CAN bus integration. Target: 3-5W output, futuristic sci-fi sounds based on vehicle speed/RPM.

## Component Selection

### Core Components

#### 1. ESP32-WROOM-32
- **CPU**: Dual-core 240MHz, plenty of processing power for audio synthesis
- **Memory**: 520KB SRAM, 4MB Flash (sufficient for audio algorithms)
- **CAN Interface**: Built-in TWAI (Two-Wire Automotive Interface) controller
- **Audio Output**: Multiple options (DAC, PWM, or I2S)
- **Power**: 5V input via voltage regulator
- **GPIO**: Plenty of pins for expansion

#### 2. CAN Transceiver: SN65HVD230
- **Purpose**: Converts TWAI logic levels to CAN bus differential signals
- **Supply**: 3.3V (direct from ESP32 regulator)
- **Pins**:
  - TXD → ESP32 GPIO17 (TWAI TX)
  - RXD → ESP32 GPIO16 (TWAI RX)
  - CANH/CANL → Vehicle CAN bus
- **Protection**: Built-in fault protection, suitable for automotive use
- **Alternative**: MCP2551 (5V) with level shifter if needed

#### 3. Buck Converter: 12V → 5V
- **Options**:
  - Pre-built module: LM2596-based module (cheap, 3A capable)
  - MP1584EN module (smaller, 3A capable)
  - Custom design: TPS54331 (more efficient, requires PCB design)
- **Recommendation**: Start with LM2596 module for prototyping
- **Input**: Vehicle 12V (actually 10-14.5V range)
- **Output**: 5V @ 2A minimum
- **Protection**: Input reverse polarity protection recommended

#### 4. Amplifier: PAM8403
- **Power**: 3W per channel at 5V supply
- **Configuration**: Use in mono mode (bridge channels) for ~5W output
  - Connect same input to both L and R inputs
  - Connect speaker between L+ and R-
  - See `AMPLIFIER_BRIDGING.md` for detailed wiring instructions
- **Input**: Requires DC-coupled input (0-5V range) or AC-coupled with bias
- **Filtering**: RC low-pass filter on input to remove PWM carrier

### Audio Output Strategy

#### Option 1: ESP32 DAC (Simplest)
- **Pins**: GPIO25 or GPIO26
- **Resolution**: 8-bit (256 levels)
- **Sample Rate**: Up to ~100kHz practically
- **Pros**: No external components, simple code
- **Cons**: Only 8-bit, some noise, single-ended output
- **Status**: Good for prototyping, might be noisy

#### Option 2: PWM with RC Filter (Recommended)
- **Pins**: Any GPIO with LEDC PWM (e.g., GPIO25)
- **Resolution**: 8-10 bits effective at audio rates
- **Sample Rate**: 20-40kHz with good filtering
- **Filter**: 2-stage RC filter (1.6kΩ + 100nF, then 10kΩ + 10µF)
- **Pros**: Better quality than DAC, still simple
- **Cons**: Requires filtering components
- **Status**: **Best balance for this project**

#### Option 3: I2S DAC (Highest Quality)
- **Chip**: PCM5102 or similar
- **Resolution**: 16-bit or better
- **Pros**: Professional audio quality
- **Cons**: More expensive, more complex, overkill for this application

### Power Supply Design

```
Vehicle 12V ─┬─[Fuse 2A]─┬─[Reverse Protection Diode]─┬─[Buck Converter]─→ 5V
             │           │                             │
             │           └─[TVS Diode to GND]         ├─→ ESP32 (via AMS1117-3.3V)
             │                                         └─→ PAM8403 (direct 5V)
             └─[Bulk Cap 100µF]
```

**Protection Components**:
- 2A fuse on 12V input
- P6KE15A TVS diode (transient voltage suppression)
- Schottky diode for reverse polarity (or P-channel MOSFET for low drop)
- 100µF electrolytic capacitor near buck converter input
- 100µF + 10µF ceramics on 5V rail
- 10µF + 100nF ceramics on 3.3V rail

### Audio Signal Path (Bridged Configuration)

```
                                                              ┌─ [10µF DC Block] ─→ PAM8403 L Input ─→ L+ ─┐
                                                              │                                             │
ESP32 GPIO25 (PWM) ─→ [RC Filter] ─→ [Volume Divider] ─→ ────┤                                       Speaker (4-8Ω)
                                                              │                                             │
                                                              └─ [10µF DC Block] ─→ PAM8403 R Input ─→ R- ─┘

Note: L- and R+ outputs left unconnected in bridged mode
```

**RC Filter Design** (for PWM option):
1. First stage: 1.6kΩ + 100nF (cutoff ~1kHz)
2. Second stage: 10kΩ + 10µF (cutoff ~1.6Hz, removes DC)
3. Volume divider: 10kΩ pot between stages for output level control

**Alternative** (for DAC option):
```
ESP32 GPIO25 (DAC) ─→ [DC Blocking 10µF] ─→ [Volume Divider] ─→ PAM8403 Input
```

### Speaker Selection
- **Impedance**: 4Ω or 8Ω (PAM8403 works with both)
- **Power**: 5W minimum rating
- **Type**: Full-range driver, weatherproof for external mounting
- **Size**: 2-3 inch diameter typical
- **Recommendation**: Dayton Audio ND65-4 or similar weatherproof driver

### Pin Assignments

| Function | ESP32 Pin | Notes |
|----------|-----------|-------|
| CAN TX | GPIO17 | TWAI TX (configurable) |
| CAN RX | GPIO16 | TWAI RX (configurable) |
| Audio Out | GPIO25 | PWM/DAC output |
| Status LED | GPIO2 | Built-in LED on most boards |
| Config Button | GPIO0 | Boot button, can use for config mode |

### PCB Layout Considerations
1. **Separate ground planes** for digital and analog if possible
2. **Keep CAN traces** CANH/CANL close together, differential routing
3. **Short audio path** from ESP32 to filter to amplifier
4. **Power supply** on edge with good bulk capacitance
5. **Mounting holes** for enclosure

### Enclosure
- Weatherproof if mounted externally
- Ventilation for amplifier heat
- Cable glands for CAN bus and power
- Separate speaker mounting or integrated

## Bill of Materials (BOM)

### Core Components
| Component | Part Number | Quantity | Est. Cost |
|-----------|-------------|----------|-----------|
| ESP32 Dev Board | ESP32-WROOM-32 | 1 | $5 |
| CAN Transceiver | SN65HVD230 Board | 1 | $2 |
| Buck Converter | LM2596 Module | 1 | $1 |
| Amplifier | PAM8403 Module | 1 | $1 |
| Speaker | 4Ω 5W Weatherproof | 1 | $5 |

### Passive Components
| Component | Value | Quantity | Notes |
|-----------|-------|----------|-------|
| Resistor | 1.6kΩ | 2 | PWM filter |
| Resistor | 10kΩ | 2 | PWM filter |
| Resistor | 120Ω | 1 | CAN termination (if needed) |
| Capacitor (ceramic) | 100nF | 4 | Decoupling |
| Capacitor (ceramic/electrolytic) | 10µF | 4 | Filter (1x) + DC blocking (2x) + decoupling (1x) |
| Capacitor (electrolytic) | 100µF | 2 | Power supply |
| Potentiometer | 10kΩ | 1 | Volume control |

### Protection
| Component | Part Number | Quantity | Notes |
|-----------|-------------|----------|-------|
| Fuse | 2A Automotive | 1 | Inline on 12V input |
| TVS Diode | P6KE15A | 1 | Transient protection |
| Schottky Diode | 1N5822 | 1 | Reverse polarity |

### Connectors
| Component | Type | Quantity | Notes |
|-----------|------|----------|-------|
| Power connector | Automotive 2-pin | 1 | 12V input |
| CAN connector | Automotive 2-pin | 1 | CANH/CANL |
| Speaker connector | 2-pin | 1 | To external speaker |

**Total estimated cost**: ~$20-25 for prototype

## Testing & Development Notes

### PAM8403 Configuration for This Project
- Your existing PAM8403 module should work fine for 3-5W output
- Bridge the two channels for ~5W output (recommended)
  - See `AMPLIFIER_BRIDGING.md` for complete wiring instructions
  - Feed same signal to both L and R inputs
  - Connect speaker between L+ and R-
- Most modules have onboard volume pots - might not need external
- Verify input coupling (AC or DC coupled) - may need to adjust

### Initial Testing
1. **Power supply**: Verify 5V output, measure ripple (should be <50mV)
2. **CAN bus**: Use scope to verify CANH/CANL differential signals
3. **Audio**: Start with simple tone generation before synthesis
4. **Thermal**: Check amplifier temp under continuous load

### Potential Upgrades
- Add SD card for storing different sound profiles
- Add Bluetooth for configuration via phone app
- Add accelerometer for additional effects (acceleration sounds)
- Multiple audio channels for directional effects
