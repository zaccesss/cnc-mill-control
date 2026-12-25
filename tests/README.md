# Tests

| File | What it does |
| --- | --- |
| [`test_machine.cpp`](test_machine.cpp) | Tests the rules on a computer: it steps the rules a millisecond at a time |
| [`test_board.cpp`](test_board.cpp) | Runs the real `firmware.hex` on a simulated Arduino Uno, presses its pins and reads its display |
| [`board.hpp`](board.hpp) | The simulated Uno with its display, built on simavr |
| [`check.hpp`](check.hpp) | Counts the checks and prints the ones that fail |

```bash
make test-rules   # the rules, in seconds
make test-board   # the real program on a simulated Uno
make test         # both
```

What is covered, with the measured results, is in [docs/testing.md](../docs/testing.md).
