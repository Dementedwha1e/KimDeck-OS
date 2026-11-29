# KimDeck OS Changelog

## v0.9.3 - Usability and Stability Update

### System
- Corrected displayed software version.
- Fixed physical MENU button keycode.
- Implemented persistent brightness settings.
- Replaced numeric brightness controls with LOW, MED and HIGH presets.
- Verified brightness persistence across warm and cold boots.
- Added safe minimum brightness protection.
- Implemented battery percentage smoothing.
- Added live SD card capacity and usage statistics.
- Fixed warm reboot display corruption through LCD power-down.
- Restored graphical system reboot controls.
- Replaced Updates with Maintenance.

### Notes
- Added saved notes browser.
- Added opening and editing of existing notes.
- Added confirmed note deletion.
- Added tap-to-rename filenames.
- Added custom filenames for new notes.
- Added duplicate filename protection.
- Corrected MENU autosave behavior.

### Reader and Files
- Added dedicated Reader browsing mode.
- Filtered Reader listings to supported documents.
- Added directory-first alphabetical sorting.
- Added directory listing limit indicator.
- Corrected Reader file descriptor cleanup.

### Infrastructure
- Added missing game source dependencies.
- Archived obsolete SD card development experiments.
- Organized personal documents into Books and Notes.
- Removed hardcoded note filename offsets.
- Established Git development branch workflow.


## v0.9.2a - Keyboard Improvements
- Added SHIFT and SMBL toggle modes.
- Added active typing mode indicators.
- Removed redundant Caps Lock functionality.
- Preserved original keyboard symbol mappings.
- Verified Notes and Terminal functionality.

## v0.9.2 - Keyboard Support
- Reverse-engineered physical keyboard mappings.
- Implemented original printed symbols.
- Added physical note saving.
- Restored normal Terminal input.

## v0.9.1 - Power Management
- Implemented graphical shutdown controls.
- Verified independent battery operation.
- Completed hardware reassembly.
- Retired UART for normal operation.
- Disabled warm restart due to display corruption.

## v0.9.0 - System Infrastructure
- Implemented automatic SD card startup.
- Added startup supervisor and crash recovery.
- Added system information and battery monitoring.
- Added adjustable screen brightness.

## v0.8 - Application Expansion
- Added external game support.
- Implemented persistent game records.
- Expanded the Game Center.

## Early Development - v0.6 to v0.7
- Reverse-engineered framebuffer and input interfaces.
- Established native ARM cross-compilation.
- Developed custom graphical interface.
- Implemented Notes, Reader, Calculator and Files.
- Developed native games.

## Known Outstanding Issues
- Safe SD card unmount requires verification.
- Battery percentage remains approximate.
- Audio interfaces require further investigation.
