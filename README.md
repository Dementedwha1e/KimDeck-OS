# KimDeck OS

A custom embedded Linux operating environment built for
the Kim Tu Dien GD7200M electronic dictionary.

Developed by Dementedwha1e.

## About

KimDeck is a personal cyberdeck project that repurposes
the original hardware of an electronic dictionary into
a standalone Linux pocket computer.

The project is also a learning experience in reverse
engineering, embedded Linux, C programming and electronics.

## Current Version

v0.9.3 - Usability and Stability Update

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

## Known Limitations

- Battery percentage is estimated from voltage.
- Audio support is not yet implemented.
- Reader currently supports plain text documents.
- Notes have an 8 KiB text buffer.
- Directory listings are limited to 128 entries.
- Wireless connectivity is not yet implemented.
- Safe SD card unmounting from within KimDeck is pending.

## Development

KimDeck is written primarily in C and uses the
original Linux 2.6.30 kernel.

The original internal firmware remains intact.
KimDeck runs from the SD card using a custom startup
hook and native ARM executable.

## Project Status

Active development toward v1.0.

See ROADMAP.md for planned features and CHANGELOG.md
for development history.

## Developer

Dementedwha1e

KimDeck 001 - One of One.
