# KimDeck OS

## Current release: v1.0

**First Stable Release / KimDeck Bootstrap**

KimDeck OS is a lightweight native operating environment
for the GD7200M, running on the original Linux kernel.

- Custom bitmap startup splash
- KimDeck 001 - One of One identity
- Native kimfetch system information command
- Dedicated About page
- Redesigned application launcher
- Shared application color palette
- Backup, rollback and recovery support
- Safe SD card unmount

### Release hardware assessment

| Metric | Result |
|---|---|
| Processor | ARM926EJ-S / STMP378X |
| Physical RAM | 32 MiB |
| Kernel-visible RAM | 29068 KiB |
| Free RAM during assessment | 19432 KiB |
| Engine executable | 63304 bytes |
| Reported engine RSS | 64 KiB |
| Shared library memory | 0 KiB |
| Bootstrap validation | 88/88 passed |
| Hardware and application regression | 55/55 passed |
| Cumulative validation checks | 190/190 passed |

Memory results represent a single runtime assessment,
not peak resource consumption.

Developer: Dementedwha1e

AI Development Assistant: ATLAS (ChatGPT)

A custom embedded Linux operating environment built for
the Kim Tu Dien GD7200M electronic dictionary.

Developed by Dementedwha1e.

## About

KimDeck is a personal cyberdeck project that repurposes
the original hardware of an electronic dictionary into
a standalone Linux pocket computer.

The project is also a learning experience in reverse
engineering, embedded Linux, C programming and electronics.

## Hardware

- ARM926EJ-S processor
- 32 MB RAM
- 480x272 LCD touchscreen
- Physical keyboard
- 32 GB SD card
- 1150 mAh rechargeable battery
- Built-in speaker, microphone and headphone jack

## Features

### System
- Automatic SD card startup
- Custom framebuffer graphical interface
- Native command terminal
- Startup supervisor and crash recovery
- Physical MENU navigation
- System shutdown and warm reboot
- Launcher reload
- Persistent LOW, MED and HIGH brightness presets
- Safe minimum brightness protection
- Smoothed battery percentage estimates
- Live SD card storage statistics

### Maintenance and Recovery
- Dedicated Maintenance interface
- Live system diagnostics
- Boot Log viewer with bounded memory usage
- Verified manual system backups
- System rollback and undo
- Brightness preference reset
- Automatic fallback after three failed launches
- Recovery Mode with on-device system restoration
- RAM-resident Safe SD Unmount
- Busy filesystem detection and failure warnings
- Verified release of both external SD mounts

### Applications
- Notes with saving, opening and editing
- Tap-to-rename note filenames
- Note deletion with confirmation
- Plain text document reader
- Reader file compatibility filtering
- Calculator
- File browser with directory-first alphabetical sorting

### Games
- Snake
- Minesweeper
- 2048
- External game support
- Persistent game records

### Input
- Original physical keyboard
- SHIFT and SMBL toggle modes
- Original keyboard symbol mappings
- Touchscreen navigation

## KimDeck Bootstrap

V1.0 introduces a host-side Python installation and
maintenance utility for verified FAT32 removable storage.

Supported operations:

- Package verification and installation planning.
- Clean installation.
- Complete file-level backup and restoration.
- Verified system repair.
- Verified updates with automatic fallback rotation.
- Interrupted-operation detection.
- Legacy ARM executable validation.
- Target-device and filesystem safeguards.

Build a clean installation package using a verified
v0.9.5 release archive:

    ./tools/build-package.sh ARCHIVE.tar OUTPUT_DIRECTORY

Inspect available Bootstrap commands:

    ./tools/bootstrap.py --help

Verify a distribution:

    ./tools/bootstrap.py verify-package PACKAGE

Plan an installation:

    ./tools/bootstrap.py plan PACKAGE MOUNTPOINT

Install onto an empty, verified FAT32 target:

    ./tools/bootstrap.py install PACKAGE MOUNTPOINT

Bootstrap does not format storage or install internal
firmware. Backups preserve files and directories, not
raw disk sectors or partition tables.

See docs/V1.0-RELEASE.md for validation results,
recovery details and known limitations.

## Known Limitations

- Battery percentage is estimated from voltage.
- Audio support is not yet implemented.
- Reader currently supports plain text documents.
- Notes have an 8 KiB text buffer.
- Directory listings are limited to 128 entries.
- Wireless connectivity is not yet implemented.
- Power off or use verified Safe SD Removal before removing the SD.
- Safe SD Removal enters a restricted RAM shutdown interface.
- Full RAM operation and SD hot swapping are deferred to v1.1.
- Physical reset successfully reboots Unit 001.
- Factory reset and internal firmware recovery remain unverified.
- Recovery requires an intact startup hook, supervisor
  and recovery executable.
- Factory-device installation is not yet supported.

## Development

KimDeck is written primarily in C and uses the
original Linux 2.6.30 kernel.

The original internal firmware remains intact.
KimDeck runs from the SD card using a custom startup
hook and native ARM executable.

### Build and Deployment

Build the native ARM executable:

    ./build.sh

Deploy to the mounted SD card:

    ./deploy.sh

After physically reconnecting the SD card,
verify persistent deployment:

    ./deploy.sh --verify

Deployment includes:

- Legacy ARM ELF validation
- Read/write mount verification
- FAT filesystem health checks
- Available storage checks
- Verified backups before installation
- Staged executable and supervisor installation
- Filesystem synchronization
- Persistent verification after reconnection

Filesystem repairs are never performed automatically.

## Project Status

V1.0 Stable is validated on GD7200M Unit 001.

Untouched factory-device compatibility remains unverified.
Experimental factory installation is developed separately.

See ROADMAP.md for planned features and CHANGELOG.md
for development history.

## Developer

Dementedwha1e

KimDeck 001 - One of One.
