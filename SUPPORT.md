# Support

## Common questions

- **Wiring it up:** [docs/wiring.md](docs/wiring.md) lists every pin and shows the 2024 circuit.
- **Why it does something:** [docs/design.md](docs/design.md) explains the stop, the reset and the watchdog.
- **It stops with "Tool fault" straight away:** nothing is connected to pin 8. Join it to ground if you have no current sensor.
- **It asks for the door before it will start:** that is on purpose. Open it and close it once after every power-on and every stop.

## Try it without any parts

The same firmware runs [in your browser](https://isaacadjei.me/projects/cnc-control#try-the-machine). It is a quick way to check whether something is the firmware or the wiring.

## Asking

- **A fault in the firmware or the notes:** [open an issue](https://github.com/zaccesss/cnc-mill-control/issues/new/choose) and pick the form that fits.
- **A question about building it:** email [eng@isaacadjei.me](mailto:eng@isaacadjei.me).
- **Anything else:** use [my contact page](https://isaacadjei.me/contact).

> [!IMPORTANT]
> For a fault that could leave the motor running, follow [SECURITY.md](SECURITY.md) and do not post it publicly.
