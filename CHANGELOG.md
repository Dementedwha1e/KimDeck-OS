# KimDeck OS Changelog

## v1.0 - First Stable Release (2026-11-29)

- Introduced KimDeck Bootstrap and clean SD distributions.
- Added verified installation, backup, restore, repair and updates.
- Hardened transaction handling and ARM executable validation.
- Validated clean installation on Unit 001.
- Completed 190 cumulative validation checks.
- Verified manual recovery, automatic fallback and safe SD removal.
- Preserved personal data through migration and recovery.
- Maintained the previous measured engine memory footprint.
- Verified physical reset and controlled shutdown behavior.
- Deferred full RAM operation and hot swapping to v1.1.
- Separated experimental factory installation from Stable.


## v0.9.5 - Identity and Appearance

Released: 2026-11-29

### Added

- Native bitmap startup splash
- Centralized system identity and developer credits
- KimDeck 001 unit identification
- Native kimfetch Terminal command
- Dedicated About page
- Shared compile-time theme SDK
- Runtime performance assessment

### Changed

- Redesigned home launcher
- Unified productivity application styling
- Updated Settings and Maintenance styling
- Updated Game Center and external game browser
- Reduced custom startup splash duration to two seconds

### Preserved

- Original factory firmware
- Existing recovery and rollback functionality
- Game-specific graphics and saved records
- User documents and settings

### Validation

- 80/80 feature and styling checks passed
- 55/55 final regression checks passed
- Performance assessment completed
- Engine executable: 63312 bytes

### Deferred

- Factory splash replacement
- Internal firmware backup and restoration research
- Physical reset button investigation

## v0.9.4 - System Maintenance and Recovery Update

### Added
- Dedicated Maintenance interface.
- System diagnostics and Boot Log viewer.
- Verified manual system backups.
- Brightness preference reset.
- Manual rollback and undo functionality.
- Automatic fallback after three failed launches.
- Recovery Mode with on-device system repair.
- RAM-resident maintenance execution.
- Safe SD Unmount with mandatory confirmation.
- Busy filesystem detection and failure handling.
- Automated build and deployment scripts.
- Read-only FAT filesystem inspection.
- ARM ELF executable validation.
- Persistent deployment verification.
- Centralized system version and developer information.
- Hardware reset investigation documentation.

### Improved
- Source code organization.
- System supervisor recovery behavior.
- Backup and restoration verification.
- Deployment safety and filesystem protection.
- Recovery preservation of existing undo history.

### Fixed
- Syscall wrapper handling.
- Storage percentage display for very low usage.
- Accidental activation of unmount confirmation.

### Verified
- Comprehensive hardware regression: 27/27 passed.
- Automatic fallback and primary system restoration.
- Manual rollback and undo functionality.
- Safe SD Unmount success and failure handling.
- Normal shutdown and warm reboot filesystem integrity.
- Persistent executable and supervisor verification.
- Recovery executable integrity and persistence.

### Known Limitations
- Physical SD removal while powered on is unsupported.
- Physical reset testing remains deferred.
- Internal firmware backup and recovery procedures
  are not yet established.
- Automatic recovery depends on intact recovery files.
- Audio and wireless functionality remain planned.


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
