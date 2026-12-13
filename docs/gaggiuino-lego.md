# Gaggiuino Lego (component) build

The Lego build wires off-the-shelf modules to the same STM32U585 Black Pill instead of using the PCB v3.0. Per
Gaggiuino's Lego schematic (rev 3.10, 2026-10-28, `schematics/stm32-comp-build.png` on gaggiuino.github.io) it uses
the same Black Pill pins as the PCB v3.0, so the PCB port runs on it with one change: the thermocouple amplifier is
a **MAX6675** module, not a MAX31855. The two chips send different frames, so the PCB build cannot read a MAX6675
(it would report a thermocouple fault and never heat).

| Function | Black Pill pin | Lego module |
|---|---|---|
| Boiler | PA15 | SSR (DC input, high = on) |
| Pump | PA1 gate, PA0 zero cross | dimmer module, DIM / Z-C |
| Three-way valve | PC13 | relay module |
| Pressure | PB6 SCL, PB7 SDA | ADS1015, ADDR to GND (0x48) |
| Thermocouple | PA5 SCK, PA6 CS, PB4 SO | MAX6675 module |
| Screen link | PA2 TX, PA3 RX | ESP32-8048S043C, GPIO18 / GPIO17 |

The thermocouple row was traced by wire colour in the schematic image. Check it on your build before flashing (next
section).

## Builds

| Env | What |
|---|---|
| `controller-gaggiuino-lego` | Lego controller, service build (MAX6675) |
| `controller-gaggiuino-lego-dev` | the same with the USB-CDC log; use it while commissioning |
| `display-sunton8048-gaggiuino-lego` | the screen, with its built-in updater reading this fork's releases |

Everything else is the PCB port unchanged; flash as in [gaggiuino-conversion.md](gaggiuino-conversion.md), with the
Lego binaries.

## Before flashing

Machine unplugged from the mains throughout.

1. **Thermocouple wiring.** With a multimeter in continuity mode check MAX6675 **SCK → PA5**, **CS → PA6**,
   **SO → PB4**. If yours differs, stop: the pins live in `GAGGIUINO_V3` in
   `lib/GaggiMateController/src/ControllerConfig.h`.
2. **Valve relay polarity.** The port drives PC13 **high = valve open**, and safe-off, reset and the fault latch all
   drive it **low**. Many relay modules switch on a *low* input instead. Power the Lego box from USB only, flash the dev
   build, and watch the relay LED: it must be **off** while idle. If the relay clicks on at idle, do not connect mains;
   an active-low relay is not supported yet, because safe-off would then energise the valve.

## First bench test

USB power only, thermocouple connected:

- The dev log (and the screen) must show room temperature, rising when you hold the probe in your hand.
- Unplug the probe from the MAX6675: within a second the log reports `Failed to read temperature: status 3`
  (open thermocouple), the temperature goes invalid and the boiler output stays off.

Then follow the self-test in [gaggiuino-after-flashing.md](gaggiuino-after-flashing.md).

## Updates

The screen's built-in updater installs `board-firmware.bin` from a release onto the controller. The PCB releases of
`Alex-ZhouZiheng/gaggiuino-to-gaggimate` contain the **MAX31855** build. A Lego controller updated from them stops
heating. So:

- Flash the screen with `display-sunton8048-gaggiuino-lego`; it reads this fork's releases.
- Publish this fork's releases with `scripts/release_gaggiuino.sh --lego <tag>`.
- Until this fork has a release, do not use "update all" on the screen.

## Status

The MAX6675 frame decoding has a host unit test (`pio test -e native -f test_max6675_frame`). The driver otherwise
mirrors `Max31855Thermocouple`, including the error window, the over-temperature callback and the boiler interlock.
Not yet run on a real Lego machine.
