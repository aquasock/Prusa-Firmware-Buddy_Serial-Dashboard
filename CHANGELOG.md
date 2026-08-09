# Changelog

All notable changes to this project will be documented in this file.

The project follows Semantic Versioning.

---
## [0.3.1]

### Added

* Added an ETA display beneath Remaining Time on the Serial Dashboard.
* ETA uses Buddy's existing estimated print-end timestamp.
* ETA respects the printer's configured timezone and 12/24-hour time format.

### Changed

* Updated the serial-printing header to display `Serial Dashboard v0.3.1`.
* Updated README documentation and dashboard layout information.

### Validation

* Validated on physical Prusa CORE One hardware using OctoPrint.
* Completed the release regression covering M117, M73, elapsed time, remaining time, ETA, M151 chamber-light control, and M150 RGB status-bar control.



## [0.3.0]

### Added

* Added `M151 W0-255` support for CORE One chamber-light brightness control.
* `M151 W` updates Buddy's native maximum chamber-light brightness setting and preserves the printer's existing lighting state logic.

### Documentation

* Documented serial control of the chamber lights with `M151`.
* Documented existing Buddy `M150` RGB status-bar control and recommended printer settings for deterministic serial ownership.



## [0.2.1]

### Fixes

* Corrected vertical alignment of M117 punctuation and glyphs with descenders.
* M117 bitmap glyphs now share the Hack font baseline instead of being vertically centered individually.

### Changed

* Serial-printing screen header now identifies the firmware UI as `Serial Dashboard v0.2.1`.



## [0.2.0] - 2026-08-07

### Added
* Larger two-line M117 display
* Progress bar repositioned
* Large centered percentage
* Inline elapsed/remaining times
* Consistent dashboard margins

### Fixes
* Corrected live time refresh

### Compatibility

* Based on Prusa Firmware Buddy 6.6.3
* Compatible with standard M117
* Compatible with standard M73
* Tested with OctoPrint



## [0.1.0] - 2026-08-07

### Added

* Initial public release
* Native serial-printing dashboard
* Two-line monospace M117 renderer
* Standard M73 progress integration
* Native Buddy progress bar
* Numeric progress percentage
* Elapsed print time
* Remaining print time
* Shared M117 message subsystem
* Hardware validation on Prusa CORE One

### Compatibility

* Based on Prusa Firmware Buddy 6.6.3
* Compatible with standard M117
* Compatible with standard M73
* Tested with OctoPrint
