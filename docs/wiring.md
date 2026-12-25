# Wiring

The pins are the ones the 2024 sketch used, plus pin 8 for the tool signal.

| Arduino pin | Part | Notes |
| --- | --- | --- |
| 2 | Red LED | Through a resistor to ground |
| 3 | Yellow LED | Through a resistor to ground |
| 4 | Green LED | Through a resistor to ground |
| 5 | Buzzer | Active buzzer, on when high |
| 6 | Emergency stop | High means stop |
| 7 | Door switch | High means open |
| 8 | Tool signal | High means a broken or jammed tool. Join it to ground if there is no sensor |
| 9 | Start button | High means pressed |
| 10 | Motor driver | High means on |
| A0, A1 | Display RS, E | 16x2 HD44780, R/W to ground |
| A2 to A5 | Display D4 to D7 | |

## The switches

The chip's pull-up is on for every input so an input with nothing connected reads high.

- **Emergency stop:** a normally closed contact from pin 6 to ground. Pressing it opens the contact. A broken wire looks the same as a press so the machine stops.
- **Door:** a switch from pin 7 to ground that is closed while the door is shut. A broken wire looks like an open door.
- **Start:** a button from pin 9 to 5 V with a 1 kΩ resistor from pin 9 to ground. A broken wire here reads as a button held down, which the firmware ignores: a press only counts after a release.

> [!NOTE]
> The prototype's buttons were ordinary push buttons. The levels are the same so they work too. They just do not notice a broken wire.

## The tool signal

A tool that jams or breaks in the work makes the motor draw more current. The 2024 brief asked for this to be noticed and the first version never did it. Pin 8 takes the answer from a current sensor with a switched output, set so that its contact to ground opens above the motor's normal current.

The motor also draws a surge for a moment as it starts so the signal has to last 150 ms before it counts. With nothing connected the pin reads high and the machine stops with "Tool fault". Without a sensor, join pin 8 to ground.

## The motor

Never drive a motor from the pin itself. The prototype's circuit used a ZTX450 transistor as the switch with a 1N4001 diode across the motor for the voltage spike when it turns off.

Add a 10 kΩ resistor from the transistor's base side to ground. The pin floats for a moment while the board resets so the resistor keeps the motor off until the firmware takes over.

## The 2024 circuit

![A drawing of the 2024 circuit: an Arduino Uno wired to a breadboard with red, yellow and green LEDs, a buzzer, two push buttons, a slide switch for the door, a transistor with a diode for the motor and a 16x2 display](../images/circuit-2024.webp)

I drew this in Cirkit Designer in May 2024. It shows the motor on pin 11, where the sketch had it at first. The finished sketch and the 2026 firmware use pin 10. The two buttons join their pins to 5 V when pressed and a resistor holds each pin low the rest of the time.
