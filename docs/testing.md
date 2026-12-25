# Testing

`make test` runs both parts. The same run happens on every push.

## The rules

[`tests/test_machine.cpp`](../tests/test_machine.cpp) steps the rules a millisecond at a time. Three things are checked at every step of every test: the motor is never on with the door open or the stop pressed, exactly one LED is lit and both lines fit the display.

| Requirement | Test |
| --- | --- |
| No start before the door has opened and closed | `door_has_to_open_and_close_first` |
| The cut lasts exactly ten seconds, then five with the door shut | `cut_lasts_ten_seconds` |
| The stop acts at once and stays | `stop_acts_at_once_and_stays`, `a_one_millisecond_press_still_stops` |
| A broken tool stops the cut and stays | `broken_tool_stops_the_cut_and_stays`, `emergency_stop_outranks_a_broken_tool` |
| The motor's starting surge is not a broken tool | `starting_surge_is_not_a_broken_tool` |
| A broken tool wire blocks a start | `broken_tool_wire_blocks_a_start` |
| One press never resets and starts | `one_press_never_resets_and_starts` |
| An open door stops the cut and the wait after it | `door_stops_the_cut_and_the_run_down` |
| A stuck Start button does nothing | `stuck_start_button_never_starts` |
| A restart during a cut needs a reset | `restart_in_a_cut_needs_a_reset` |
| The clock going back to zero after 49.7 days changes nothing | `clock_can_wrap_round` |

## The real program

[`tests/test_board.cpp`](../tests/test_board.cpp) loads `firmware.hex` into simavr, presses the pins and reads the display the way its own controller would. Results on 25 December 2026:

| Measured | Result |
| --- | --- |
| Motor on for one cut | 10 s, within 0.1 ms |
| Slowest stop out of 60, pressed at different points of the loop | 1 to 2 µs, depending on the compiler |
| Motor off after the tool signal goes high | 150 ms |
| Motor off after the program hangs | 256 ms |

> [!NOTE]
> The simulator runs the chip's instructions with their real timing. It does not model the motor, contact bounce or electrical noise. Those need the board.

## The 2024 test plan

I wrote twelve tests for the breadboard in May 2024. This is where each one stands with the 2026 firmware. "Both" means the rules and the simulated board.

| 2024 test | 2026 firmware |
| --- | --- |
| Emergency stop during a cut | Both. The buzzer sounds for 2 s, where the plan said 10 |
| No start with the door open | Tested in the rules |
| Door closed again after being opened | Both |
| Start button begins a cut | Both |
| The cut lasts ten seconds | Both, within 0.1 ms |
| Five seconds at the end of a cycle | Both |
| Door opened during a cut | Both |
| Back to normal after an emergency stop | Both. It takes a person pressing **Start** |
| Power cut | The memory is lost so the machine starts with the motor off. A restart without a power cut is tested in both |
| Clear messages on the display | Every message fits its line, checked at every step |
| LEDs and buzzer in each alert | Exactly one LED is lit, checked at every step |
| A whole run from start to finish | Tested on the simulated board |

The brief also asked for a response to a broken tool. That is new in 2026.
