# Design

## Two parts

[`machine.cpp`](../src/machine.cpp) holds the rules: given the switches and the time, what should the outputs be? It knows nothing about pins so it compiles on a computer and is tested there in seconds.

[`main.cpp`](../src/main.cpp) holds the hardware: pins, the timer, the interrupt, the watchdog and the display. It asks the rules what to do on every pass.

## Stopping does not depend on the main loop

The emergency stop and the door share a pin-change interrupt. It turns the motor pin off itself and leaves a note for the main loop so even a 10 µs press is not missed.

There is a gap to close. The loop may have read the switches just before the press and be about to turn the motor on. So `drive_motor()` reads the pins once more with interrupts off and has the last word.

## Stopping and starting are not treated alike

A stop counts on the first reading. Going back needs a level that has held still for 20 ms. A bouncing switch or a burst of noise can therefore stop the machine for no reason. It cannot start it.

## A broken tool can wait a moment

The tool signal goes through the rules and not through the interrupt. It has to last 150 ms, otherwise the surge of a motor starting would look like a broken tool. Nobody is in danger in that time: the door is shut and the emergency stop still acts at once.

The signal is read in every state. A broken sensor wire therefore shows up before a cut and not during one.

## A press counts once

**Start** also resets the machine, which could be dangerous: one long press might reset it and then start it. A press only counts after a release. The door has to be opened and closed again as well.

## When the program itself fails

The watchdog resets the board if a pass takes longer than about 250 ms. A mark in memory says whether the motor was on at that moment. If it was, the machine comes back in the stopped state with "Board restarted" on the display. After a power cut the memory is lost, which is fine: the machine always starts with the motor off and asks for the door.

## Things left out

- **Carrying on after a power cut.** My 2024 notes suggested saving the state. A cut that continues by itself when the power returns is a danger so the firmware forgets on purpose.
- **A door lock.** The prototype has no lock so the five second wait is a message and a stop if the door opens early.
