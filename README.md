# CNC Mill Control

A door interlock, an emergency stop and a timed cutting cycle for a CNC milling machine, running on an Arduino Uno.

[![Tests](https://github.com/zaccesss/cnc-mill-control/actions/workflows/tests.yml/badge.svg)](https://github.com/zaccesss/cnc-mill-control/actions/workflows/tests.yml)
[![Release](https://img.shields.io/github/v/release/zaccesss/cnc-mill-control?label=release)](https://github.com/zaccesss/cnc-mill-control/releases/latest)
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green.svg)](LICENSE)
[![DOI](https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25856754-blue.svg)](https://doi.org/10.5281/zenodo.25856754)

![The breadboard prototype in 2024: an Arduino Uno, status LEDs, a buzzer, a small motor and a display that reads Cutting](images/prototype-cutting.webp)

I built the prototype at college in May 2024. In December 2026 I came back to it with two more years of embedded work behind me and wrote the firmware again. It fits the same wiring with one more connection, on pin 8.

| | |
| --- | --- |
| [`original/6cnc.ino`](original/6cnc.ino) | The 2024 sketch, exactly as it ran on the breadboard |
| [`src/`](src) | The 2026 firmware |

> [!IMPORTANT]
> The new firmware is tested on a simulated Arduino Uno. It has not run on the breadboard, which I took apart after the course. It is a learning project too: a real machine needs a safety-rated stop circuit that cuts the motor's power without any software.

## What it does

- The door has to be opened and closed once before anything can start.
- **Start** runs the motor for ten seconds with a countdown on the display. The door then stays shut for five more.
- Opening the door or pressing the emergency stop cuts the motor in a few microseconds and sounds the buzzer.
- A broken or jammed tool, seen by a current sensor, stops the cut too.
- After a stop nothing moves until the stop is released and a person presses **Start** to reset. That press never starts the motor.

```mermaid
stateDiagram-v2
    [*] --> OpenDoor
    OpenDoor --> CloseDoor: door opened
    CloseDoor --> Ready: door closed
    Ready --> CloseDoor: door opened
    Ready --> Cutting: Start
    Cutting --> RunDown: 10 s
    RunDown --> Ready: 5 s
    Cutting --> Stopped: stop or door
    RunDown --> Stopped: stop or door
    Cutting --> Stopped: tool fault
    Ready --> Stopped: stop
    Stopped --> OpenDoor: stop released,<br/>Start pressed
```

## What changed from 2024

| | 2024 sketch | 2026 firmware |
| --- | --- | --- |
| Emergency stop during a cut | Read between steps, up to 250 ms late | Hardware interrupt, 1 to 2 µs in the simulator |
| After the stop | The cutting loop kept counting its steps and the machine was ready again by itself | Latched until a person resets it |
| Door during a cut | Not read until the cycle had ended | Same interrupt as the stop |
| Broken tool | Asked for in the brief but never built | A current sensor's signal, ignored for the first 150 ms because of the motor's starting surge |
| Waiting | `delay()` so nothing else runs | A millisecond clock so every input is read on every pass |
| A program that hangs | The motor stays on | A watchdog takes it off in about 256 ms and the board comes back stopped |
| Display | "Close Door to Start", three characters too long | Two lines that fit, with the seconds left |

The reasons are in [docs/design.md](docs/design.md).

## Build and test

You need `make`, a C++ compiler, `avr-gcc` with `avr-libc` and [simavr](https://github.com/buserror/simavr).

```bash
make          # builds build/firmware.hex
make test     # tests the rules, then the real program on a simulated Uno
make flash PORT=/dev/ttyACM0   # needs avrdude and a board
```

Wiring is in [docs/wiring.md](docs/wiring.md) with the 2024 circuit and what the tests cover is in [docs/testing.md](docs/testing.md).

## Photos

| On the bench | The 2024 sketch |
| --- | --- |
| ![The prototype beside a laptop, with a box of parts, a small motor and a 9 V battery](images/bench.webp) | ![The first lines of the 2024 sketch in the Arduino IDE](images/sketch-in-the-ide.webp) |

The full write-up is on [my site](https://isaacadjei.me/projects/cnc-control) and you can [try the firmware in your browser](https://isaacadjei.me/projects/cnc-control#try-the-machine) there.

## Documentation

| File | What it covers |
| --- | --- |
| [docs/design.md](docs/design.md) | How it decides, stops and gets going again |
| [docs/wiring.md](docs/wiring.md) | Every pin and what a broken wire does |
| [docs/testing.md](docs/testing.md) | What is tested, the measured results and the 2024 tests |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each version |

## Contributing and support

Fixes, tests and wiring notes are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). [SUPPORT.md](SUPPORT.md) answers the common questions and says how to reach me. Everyone taking part follows the [code of conduct](CODE_OF_CONDUCT.md).

> [!IMPORTANT]
> Report a fault that could leave the motor running privately. [SECURITY.md](SECURITY.md) says how.

To cite this project, use "Cite this repository" on GitHub or [CITATION.cff](CITATION.cff).

## Licence

[MIT](LICENSE)
