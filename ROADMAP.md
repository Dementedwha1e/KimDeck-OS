# KimDeck OS Development Roadmap

## Current development status

### v0.9.5 - Identity and Appearance: COMPLETE

- [x] Custom startup splash
- [x] Developer credits and system identity
- [x] Native kimfetch
- [x] Dedicated About page
- [x] Launcher redesign
- [x] Shared application theme
- [x] Performance assessment
- [x] Final hardware regression

### v1.0 - First Stable Release / KimDeck Bootstrap: COMPLETE

- [x] Installation dependency audit
- [x] Source and distribution cleanup
- [x] Self-contained SD installation package
- [x] KimDeck Bootstrap installation utility
- [x] Installation safeguards and verification
- [x] Fresh SD installation on Unit 001
- [x] Installation and recovery documentation
- [x] Full hardware regression testing
- [x] Verified stable release backup
- [x] GitHub distribution

V1.0 Stable targets the verified Unit 001 hardware
configuration. Factory-device injection is not a
stable release requirement.

### v1.0 Experimental - Factory Injector Beta

- [ ] Branch from completed v1.0 stable release
- [ ] Investigate factory startup hook requirements
- [ ] Prepare experimental injection package
- [ ] Provide automatic installation diagnostics
- [ ] Document installation and removal
- [ ] Publish separately from stable releases
- [ ] Validate on untouched GD7200M when available

Branch: experimental/factory-injector

Virtual Lab research:

- [ ] Investigate original firmware boot behavior
- [ ] Reconstruct isolated factory userspace
- [ ] Investigate compatible ARM emulation
- [ ] Test experimental installation workflows
- [ ] Preserve original firmware images and checksums

Exact STMP378X hardware emulation and factory
installation remain unverified.

Factory compatibility remains unverified until
tested on untouched hardware. This experimental
offshoot does not block v1.0 stable or v1.1a.

No intentional internal firmware modifications
are planned for either distribution.

### Planned expansion

- v1.1a: Speaker and headphone support
- v1.1b: Microphone and game audio
- v1.1c: Native Piano application
- v1.1d: Classic DOOM port
- v1.1e: Full RAM mode and SD hot swapping
- v1.2: ESP32 wireless integration
- v1.3: Meshtastic and modular expansion

Factory splash replacement remains optional future
firmware research. Internal firmware modifications
require verified backups and a recovery procedure.

## v0.9.2a - Completed
- [x] Automatic SD card boot
- [x] Independent battery operation
- [x] Native graphical interface
- [x] Core applications and games
- [x] Physical keyboard support
- [x] SHIFT and SMBL toggle modes
- [x] Shutdown controls
- [x] Local development backup

## v0.9.3 - Usability and Stability
- [x] Correct version numbering
- [x] Physical MENU button
- [x] Persistent brightness settings
- [x] LOW, MED and HIGH brightness presets
- [x] Safe minimum brightness
- [x] Live storage statistics
- [x] Battery percentage smoothing
- [x] Saved notes browser
- [x] Open and edit saved notes
- [x] Delete notes with confirmation
- [x] Tap-to-rename notes
- [x] Custom note filenames
- [x] Reader document filtering
- [x] Alphabetical file sorting
- [x] Directories displayed before files
- [x] Organize active SD card filesystem
- [x] Organize personal documents
- [x] Restore warm reboot functionality
- [x] Add Maintenance page
- [x] Track required game source dependencies

## v0.9.4 - System Maintenance and Recovery
- [x] Maintenance interface
- [x] System diagnostics
- [x] Boot log viewer
- [x] Verified manual system backups
- [x] Manual rollback
- [x] Undo rollback
- [x] Reset brightness preferences
- [x] Automatic crash recovery
- [x] Recovery Mode
- [x] On-device emergency system restoration
- [x] RAM-resident maintenance interface
- [x] Safe SD card unmount
- [x] Unmount confirmation
- [x] Busy filesystem detection
- [x] Organize development source files
- [x] Standardize build scripts
- [x] Harden deployment scripts
- [x] FAT filesystem health checks
- [x] ARM ELF validation
- [x] Persistent deployment verification
- [x] Power management regression testing
- [x] Investigate physical reset button
- [x] Document hardware research
- [x] Centralized version numbering
- [x] Comprehensive regression testing (27/27)
- [x] Final automatic recovery testing

## v1.1a - Audio
- [ ] Reverse-engineer audio interfaces
- [ ] Built-in speaker support
- [ ] Headphone output
- [ ] Volume controls

## v1.1b - Audio Expansion
- [ ] Microphone support
- [ ] Game sound effects

## v1.1c - KimDeck Piano
- [ ] Playable piano in Game Center
- [ ] Physical keyboard controls
- [ ] Adjustable octave and volume

## v1.1d - Classic DOOM
- [ ] Investigate DoomGeneric
- [ ] Native ARM compilation
- [ ] Framebuffer rendering
- [ ] Physical keyboard controls
- [ ] Performance testing

## v1.1e - RAM Mode and Storage Independence

- [ ] Full RAM-resident interface
- [ ] Storage-independent applications
- [ ] Temporary RAM workspace
- [ ] Protect unsaved RAM data
- [ ] Dynamic external SD detection
- [ ] Verified SD remounting
- [ ] Repeated SD hot swapping
- [ ] RAM resource assessment
- [ ] Improved SD usage display and units

## v1.2 - Wireless Expansion
- [ ] ESP32 integration
- [ ] Wi-Fi connectivity
- [ ] Bluetooth support
- [ ] Wireless file transfers
- [ ] Investigate battery upgrades

## v1.3 - Modular Expansion
- [ ] Meshtastic integration
- [ ] LoRa communication
- [ ] External hardware modules
- [ ] GPS experiments

## Outstanding Limitations
- [x] Verify safe SD card unmounting
- [ ] Establish internal firmware backup procedure
- [ ] Establish internal firmware restoration procedure
- [x] Verify physical reset button behavior
- [ ] Investigate intermittent SD write failures
- [x] Extended warm reboot stability testing
- [ ] Verify factory recovery procedure
- [ ] Inspect power button and rear shell alignment

## Long-Term Goals
- Native application SDK
- Retro emulation
- Offline navigation
- Improved power management
- Modular hardware expansion

All future features are subject to hardware limitations
and successful driver testing.

Developed by Dementedwha1e.
