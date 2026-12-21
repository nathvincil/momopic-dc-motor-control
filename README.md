# DC motor control on MOMOPIC (ATmega2560)

Firmware and two custom PCBs that drive a DC motor through an LMD18200 H-bridge, measure its speed with an optical encoder, and show live RPM on an LCD. I built this during a five-week engineering internship at Collège Montmorency (Laval, Quebec) in January and February 2025, and demoed it at the college Open House.

![Final build: MOMOPIC base board with the Arduino Mega, LCD, switches and motor driver](docs/images/final-build.jpg)

## Who made what

MOMOPIC is the college's modular electronics teaching platform. It existed before my internship.

| Part | Made by |
|---|---|
| Motor-control firmware | Me |
| LMD18200 motor driver PCB | Me: schematic and two-layer layout. Fabricated and used in the final build |
| LCD interface PCB | Me: schematic and two-layer layout. **Design only, never tested** |
| Power supply board | College design. I soldered it and load-tested its rails. Its files are not included here |
| MOMOPIC base board | College design, not included here |
| LCD and switch modules in the photos | Existing modules |

## How it works

```
switches ──> ATmega2560 ──PWM + DIR──> LMD18200 ──> DC motor
                 │  ▲                                  │
        LCD <────┘  └───── encoder pulses (ICP5) <─────┘
```

- **PWM:** Timer 0 in phase-correct mode, prescaler 64, about 490 Hz at 16 MHz. The output is inverted, so `OCR0B = 255` stops the motor.
- **Speed measurement:** Timer 5 input capture timestamps each falling encoder edge. The interrupt computes the interval, including when the 16-bit counter wraps.
- **Calibration:** five handheld-tachometer readings from 166 to 775 RPM gave `RPM = 0.1002 × Hz − 7.772`.
- **Interlocks:** the motor stops if both direction switches are on, or neither. The speed setting is clamped so it cannot wrap from slow to full speed.

Speed control is **open loop**: the switches set the duty cycle, and the measured RPM is only displayed.

![Encoder channels A and B with the PWM signal](docs/images/scope-encoder-pwm.jpg)

| Encoder (Hz) | Tachometer (RPM) |
|---:|---:|
| 1736 | 166 |
| 3125 | 300 |
| 3906 | 390 |
| 5200 | 510 |
| 7812 | 775 |

## Motor driver board

| Schematic | Layout | Installed |
|---|---|---|
| ![Driver schematic](docs/images/driver-schematic.png) | ![Driver layout](docs/images/driver-layout.png) | ![Driver installed](docs/images/driver-board-installed.jpg) |

This board arrived late because fabrication paused for Chinese New Year. I developed with an older H-bridge module first. Moving to this board replaced two direction signals with a single `DIR` pin.

## LCD interface board (design only)

| Schematic | Layout | 3D view |
|---|---|---|
| ![LCD schematic](docs/images/lcd-schematic.png) | ![LCD layout](docs/images/lcd-layout.png) | ![LCD 3D view](docs/images/lcd-3d.png) |

## Known limitations

`firmware/main.cpp` is the most complete listing I recovered, kept as I wrote it, with French comments. I no longer have the original Microchip Studio project, and I have not rebuilt or retested this copy.

- The wrap calculation uses 65535 where 65536 is correct, a one-tick error.
- `diffintime` is 16 bits and is read in the main loop without disabling interrupts, so a read can be torn.
- There is no timeout when pulses stop, so the display can hold an old speed.
- The displayed direction comes from the switches. The encoder phase is sampled into `sense`, but this version never uses it.
- The LCD is re-initialised in the main loop, which is slow and can flicker.

Next step: fix these, then close the loop with a PI speed controller.

## Files

- `firmware/main.cpp`: AVR C++ using direct register access, plus the Arduino `LiquidCrystal` library
- `hardware/lmd18200-driver/`: Altium schematic and PCB
- `hardware/lcd-interface/`: Altium schematic and PCB
- `docs/images/`: photos, scope capture and design screenshots from my internship report

**Tools:** Altium Designer, Microchip Studio, oscilloscope, multimeter, tachometer.
