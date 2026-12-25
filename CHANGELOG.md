# Changelog

All notable changes to this project are documented in this file. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [1.0.0] - 2026-12-25

### Added

- New firmware for the same wiring: a state machine that never blocks, an emergency stop and door switch on a hardware interrupt, a stop that stays latched until a person resets it, a watchdog and a countdown on the display
- A tool signal on pin 8 that stops the cut when the motor draws too much current
- Tests for the rules and a test that runs the real program on a simulated Arduino Uno
- The 2024 sketch, unchanged, in `original/`
- Wiring, design and testing notes with photos of the prototype, the 2024 circuit and where each of the 2024 tests stands now
