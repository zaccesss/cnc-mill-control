# Firmware

The 2026 program for an Arduino Uno. It uses `avr-libc` directly, without the Arduino libraries.

| File | What it holds |
| --- | --- |
| [`main.cpp`](main.cpp) | Pins, the clock, the stop and door interrupt, the watchdog and the main loop |
| [`machine.cpp`](machine.cpp), [`machine.hpp`](machine.hpp) | The rules: the door check, the timed cut, faults and what a stop needs before a new cut. The times are at the top of the header |
| [`lcd.cpp`](lcd.cpp), [`lcd.hpp`](lcd.hpp) | The 16x2 display, one character at a time so the loop stays quick |
| [`settled.hpp`](settled.hpp) | Ignores a switch until it has held still |

`make` builds `build/firmware.hex` from these files. The reasons behind them are in [docs/design.md](../docs/design.md).
