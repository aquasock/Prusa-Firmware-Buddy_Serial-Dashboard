# Prusa-Firmware-Buddy_Serial-Dashboard

A lightweight enhancement to **Prusa Firmware Buddy** that replaces the static serial-printing image with a native dashboard powered by standard G-code commands such as **M117** and **M73**.

The goal of this project is to improve the serial-printing experience while preserving the look, behavior, and design philosophy of the original Prusa interface.

The firmware is developed and tested on a stock **Prusa CORE One** printer.

---

![Serial Dashboard running on a Prusa CORE One](docs/images/demo1.jpg)

## Features

* Native serial-printing dashboard
* Large two-line monospace M117 message display
* Standard M73 progress integration
* Native Buddy progress bar
* Large numeric progress percentage
* Elapsed print time
* Remaining print time
* Estimated completion time (ETA)
* Native chamber-light brightness control through M151
* Existing Buddy M150 RGB status-bar control compatible with serial operation
* Preserves the standard Prusa controls and overall interface design
* Tested on physical hardware

---

## Compatibility

### Base firmware

* Prusa-Firmware-Buddy 6.6.3

### Hardware tested

* Prusa CORE One

### Host software tested

* OctoPrint

### Relevant G-code

* `M117` — dashboard status messages
* `M73` — print progress and remaining-time updates
* `M151 W0-255` — chamber-light maximum brightness
* `M150` — existing Buddy RGB status-bar control

The dashboard intentionally uses standard or existing Buddy G-code interfaces wherever possible to maintain compatibility with common host software.

---

## Building

This project uses the standard Prusa Firmware Buddy build system.

Clone this repository and follow the normal Prusa Firmware Buddy build procedure. No additional build steps are required.

For the CORE One release build:

```bash
python3 utils/build.py --preset coreone --build-type release
```

---

## Installation

1. Build the firmware.
2. Flash the generated firmware to the printer.
3. Start a serial print from a supported host such as OctoPrint.

---

## Dashboard Layout

The dashboard uses the area normally occupied by the stock serial-printing content while retaining the standard Prusa controls.

```text
+--------------------------------------------+
|         Serial Dashboard v0.3.1            |
|                                            |
|  M117 STATUS MESSAGE                       |
|  SECOND LINE OF MESSAGE                    |
|                                            |
|  Elapsed 01:23    %    Remaining  02:41    |
|  Layer   84/250        ETA         3:52 PM |
|                                            |
|  ███████████████████████░░░░░░░░░░░░       |
|                                            |
|           [ PAUSE ]    [ STOP ]            |
+--------------------------------------------+
```

The exact appearance depends on the printer's native Buddy UI, but the dashboard is designed to look and behave like part of the existing interface rather than a separate application.

---

## How It Works

```text
Host (for example, OctoPrint)
              │
              │
         M117 / M73
              │
              ▼
    Prusa Firmware Buddy
              │
              ▼
       Serial Dashboard
```

The dashboard combines:

* standard M117 status messages
* standard M73 progress updates
* existing Buddy progress widgets
* existing Buddy print-time calculations

No proprietary host extensions are required.

---

## Serial Hardware Control

Serial Dashboard extends Buddy's existing `M151` command with native CORE One chamber-light brightness control.

### Chamber Lights

```gcode
M151 W0
M151 W64
M151 W128
M151 W255
```

`W` accepts values from `0` to `255` and sets Buddy's native maximum chamber-light brightness.

The value is stored through the printer's existing configuration system, remains synchronized with the printer UI, and persists across reboots.

For deterministic external brightness control, the recommended printer settings are:

* **Chamber Lights:** On
* **Chamber Dimming:** Never

With automatic chamber dimming enabled, `M151 W...` still updates the stored maximum brightness. However, while Buddy is in its dimmed lighting state, the currently visible brightness is controlled by the separate native dimmed-brightness setting. The new maximum brightness becomes visible when Buddy returns to its active lighting state.

`M151 W0` does not force Buddy's lighting state to Off. It sets the native maximum brightness to zero. Likewise, `M151 W255` sets maximum brightness without forcing the lighting state On. Buddy remains responsible for its normal lighting state logic.

### RGB Status Bar

Official Buddy firmware already supports RGB status-bar control through `M150`. **Serial Dashboard does not modify this functionality.**

For deterministic serial control of the RGB status bar, set:

* **RGB Status Bar:** Off

With Buddy's automatic RGB status-bar control disabled, M150 can be used as the external controller.

Examples:

```gcode
; Solid red
M150 A0 R255 G0 B0

; Solid green
M150 A0 R0 G255 B0

; Solid blue
M150 A0 R0 G0 B255

; Solid white
M150 A0 R255 G255 B255

; Pulsing cyan with a 2000 ms period
M150 A1 R0 G255 B255 P2000
```

Custom M150 colors and animations have been tested on the CORE One and remain active when **RGB Status Bar** is disabled.

When **RGB Status Bar** is enabled, Buddy's native printer-state lighting remains active and may replace externally supplied M150 colors or animations.

### Serial Lighting Philosophy

For predictable external lighting control, only one controller should own a lighting function at a time.

For full serial control:

* Set **Chamber Dimming** to **Never** when controlling chamber brightness with M151.
* Set **RGB Status Bar** to **Off** when controlling the RGB status bar with M150.

Leaving the native automatic lighting features enabled is safe, but Buddy may continue to change lighting according to its normal printer-state logic.

---

### Chamber fan

CORE One's official Buddy firmware already supports serial control of the chamber fan through `M106 P3`. Serial Dashboard does not modify this behavior.

The chamber fan can be placed under manual serial control using values from `0` to `255`:

```gcode
M106 P3 S0
M106 P3 S64
M106 P3 S128
M106 P3 S192
M106 P3 S255
```

For example, `S128` requests approximately 50% fan output, while `S255` requests full output.

To return the chamber fan to Buddy's native automatic control:

```gcode
M106 P3 R
```

Manual PWM control and the return to automatic control have been validated on physical Prusa CORE One hardware.

### Advanced Filtration System

Buddy also contains serial-control support for the Advanced Filtration System fan. This functionality has not been validated by this project because the development printer is not equipped with the filtration system.

For that reason, Advanced Filtration System serial control is currently considered **untested** and is not documented as a supported Serial Dashboard workflow.

### Layer Progress

Serial Dashboard can display current and total layer count using two lightweight M117 metadata messages:

```gcode
M117 SD_TOTAL_LAYERS 250
M117 SD_LAYER 84
```

These two exact prefixes are treated as Serial Dashboard metadata and do not replace the normal visible M117 status message.

All other M117 messages continue to be displayed normally.

For OrcaSlicer, add the following to **Machine start G-code**:

```gcode
M117 SD_TOTAL_LAYERS {total_layer_count}
M117 SD_LAYER 1
```

Add the following to **After layer change G-code**:

```gcode
M117 SD_LAYER {layer_num + 1}
```

The dashboard will then display:

```text
Layer 84/250
```

This metadata convention is intentionally low risk. On firmware that does not understand the Serial Dashboard metadata prefixes, the commands behave as ordinary M117 messages and have no printer-control side effects.

## Testing

Every release is validated using:

* a release build
* firmware flashing on physical hardware
* serial printing through OctoPrint
* a release regression G-code test
* visual verification of dashboard behavior and relevant firmware features

Regression tests use M117 messages to identify the test currently being performed on the printer display.

---

## Known Limitations

Current limitations include:

* M117 text is rendered using the generated Serial Dashboard font set
* M117 messages are limited to two display lines
* USB printing continues to use the standard Buddy printing screen
* `M151 W` controls the native maximum chamber-light brightness only; Buddy's separate dimmed-brightness setting remains under native firmware control
* Deterministic M150 RGB control requires the native **RGB Status Bar** feature to be disabled

These limitations are intentional where possible to preserve compatibility with Buddy's existing behavior and common host software.

---

## AI-Assisted Development

Development of this project has been assisted by OpenAI ChatGPT for architecture discussions, implementation ideas, debugging, documentation, and code review.

AI-generated output is treated as draft engineering input. Every released change is reviewed, built, flashed, and validated on physical hardware by the project maintainer before release.

---

## License

This repository is a fork of Prusa Firmware Buddy.

Please refer to the upstream project for licensing information.

The bundled Hack font is distributed under its own license:

```text
utils/m117/LICENSE-Hack.md
```

---

## Acknowledgements

This project builds upon the work of:

* Prusa Research
* The Marlin Project
* The OctoPrint community
* The Hack font project

Thank you to everyone who contributes to open-source firmware and 3D printing.
