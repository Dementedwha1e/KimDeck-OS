# KimDeck OS

A custom embedded Linux operating environment built for
the Kim Tu Dien GD7200M electronic dictionary.

Developed by dementedwha1e.

## About

KimDeck is a personal cyberdeck project that repurposes
the original hardware of an electronic dictionary into
a standalone Linux pocket computer.

The project is also a learning experience in reverse
engineering, embedded Linux, C programming and electronics.

## Current Version

v0.9.2a - Development build

## Hardware

- ARM926EJ-S processor
- 32 MB RAM
- 480x272 LCD touchscreen
- Physical keyboard
- 32 GB SD card
- 1150 mAh rechargeable battery
- Built-in speaker, microphone and headphone jack

## Features

- Automatic SD card startup
- Custom framebuffer graphical interface
- Native command terminal
- Notes and text reader
- Calculator
- File browser
- Snake, Minesweeper and 2048
- External game support
- Persistent game records
- Battery monitoring
- Adjustable brightness
- Physical keyboard symbol support
- Shutdown controls
- Crash recovery and fallback

## Known Issues

- Physical MENU button is not functional.
- Warm reboot causes display corruption.
- Displayed version number is outdated.
- Battery percentage is approximate.
- Audio support is not yet implemented.

## Development

KimDeck is written primarily in C and uses the
original Linux 2.6.30 kernel.

The original internal firmware remains intact.

## Project Status

Active development toward v1.0.

See ROADMAP.md for planned features and CHANGELOG.md
for development history.

## Developer

dementedwha1e

KimDeck 001 - One of One.
