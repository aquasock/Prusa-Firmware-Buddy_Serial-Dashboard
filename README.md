# Prusa-Firmware-Buddy_Serial-Dashboard

A lightweight enhancement to **Prusa Firmware Buddy** that replaces the static serial-printing image with a native dashboard powered entirely by the standard **M117** and **M73** G-code commands.

The goal of this project is to improve the serial-printing experience while preserving the look, behavior, and design philosophy of the original Prusa interface. The firmware was developed and tested on a stock Prusa CORE One printer.
---

![Serial Dashboard During Print](docs/images/demo1.jpg)
![Serial Dashboard During Print](docs/images/demo2.jpg)

## Features

* Native serial-printing dashboard
* Two-line monospace M117 message display
* Standard M73 progress integration
* Native Buddy progress bar
* Numeric progress percentage
* Elapsed print time
* Remaining print time
* Preserves the original Prusa header, footer, and control buttons
* Tested on physical hardware

---

## Compatibility

### Base firmware

* Prusa-Firmware-Buddy 6.6.3

### Hardware tested

* Prusa CORE One

### Host software tested

* OctoPrint

### Supported G-code

* M117
* M73

The implementation intentionally follows the standard behavior expected by common host software.

---

## Building

This project uses the standard Prusa Firmware Buddy build system.

Clone this repository and follow the normal Prusa Firmware Buddy build procedure. No additional build steps are required.

---

## Installation

1. Build the firmware.
2. Flash the printer.
3. Start a serial print from a supported host.

---

## Dashboard Layout

The dashboard occupies only the space previously used by the stock serial-printing image.

```
+--------------------------------------------+

M117 Status Message
(two-line monospace display)

              42%

█████████████████████░░░░░░░░

Elapsed            Remaining
01:23              02:41

+--------------------------------------------+
```

The original Prusa header, footer, and control buttons remain unchanged.

---

## How It Works

```
Host (OctoPrint)

      │

M117 and M73

      │

Prusa Firmware Buddy

      │

Serial Dashboard
```

The dashboard combines:

* standard M117 messages
* standard M73 progress updates
* existing Buddy progress widgets
* existing Buddy print-time calculations

No proprietary host extensions are required.

---

## Testing

Every release is validated using:

* clean build
* firmware flash
* physical printer testing
* the regression G-code in `examples/serial_dashboard_regression.gcode`

---

## Known Limitations

Current limitations include:

* ASCII-only M117 renderer
* Two-line M117 display
* USB printing continues to use the standard Buddy printing screen

These limitations are intentional for the initial release and help preserve compatibility with existing host software.

---

## AI-assisted Development

Development of this project has been assisted by OpenAI ChatGPT for architecture discussions, implementation ideas, debugging, documentation, and code review.

AI-generated output is treated as draft engineering input. Every released change is reviewed, built, flashed, and validated on physical hardware by the project maintainer before release.

---

## License

This repository is a fork of Prusa Firmware Buddy.

Please refer to the upstream project for licensing information.

The bundled Hack font is distributed under its own license:


utils/m117/LICENSE-Hack.md

---

## Acknowledgements

This project builds upon the work of:

* Prusa Research
* The Marlin Project
* The OctoPrint community
* The Hack font project

Thank you to everyone who contributes to open-source firmware and 3D printing.
