#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/wdt.h>
#include <util/atomic.h>

#include "lcd.hpp"
#include "machine.hpp"

// same pins as the 2024 sketch so the prototype's wiring still fits, with the tool signal added on pin 8
namespace {

constexpr uint8_t RED = _BV(PD2);
constexpr uint8_t YELLOW = _BV(PD3);
constexpr uint8_t GREEN = _BV(PD4);
constexpr uint8_t BUZZER = _BV(PD5);
constexpr uint8_t STOP = _BV(PD6);
constexpr uint8_t DOOR = _BV(PD7);
constexpr uint8_t TOOL = _BV(PB0);
constexpr uint8_t START = _BV(PB1);
constexpr uint8_t MOTOR = _BV(PB2);

volatile uint32_t milliseconds = 0;
volatile uint8_t tripped = 0;

// kept through a reset but not through a power cut so a restart in the middle of a cut is noticed
constexpr uint16_t MOTOR_WAS_ON = 0xC07A;
uint16_t motor_mark __attribute__((section(".noinit")));

uint32_t now() {
    uint32_t copy;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { copy = milliseconds; }
    return copy;
}

void set(volatile uint8_t &port, uint8_t bit, bool on) {
    port = static_cast<uint8_t>(on ? port | bit : port & ~bit);
}

Inputs read_inputs() {
    uint8_t seen;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        // a press too short for the loop to catch is still in the note the interrupt left
        seen = static_cast<uint8_t>(PIND | tripped);
        tripped = 0;
    }
    const uint8_t rest = PINB;
    return Inputs{(seen & STOP) != 0, (seen & DOOR) != 0, (rest & START) != 0, (rest & TOOL) != 0};
}

void drive_motor(bool wanted) {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        // the rules ran on an earlier reading so the pins get the last word
        const bool safe = !tripped && !(PIND & (STOP | DOOR));
        const bool on = wanted && safe;
        set(PORTB, MOTOR, on);
        motor_mark = on ? MOTOR_WAS_ON : 0;
    }
}

} // namespace

// cuts the motor in hardware time, whatever the main loop is doing
ISR(PCINT2_vect) {
    const uint8_t bad = PIND & (STOP | DOOR);
    if (bad) {
        PORTB &= static_cast<uint8_t>(~MOTOR);
        tripped |= bad;
    }
}

ISR(TIMER0_COMPA_vect) { milliseconds++; }

int main() {
    MCUSR = 0; // the watchdog stays on after it has reset the board until this is cleared
    wdt_disable();

    PORTB &= static_cast<uint8_t>(~MOTOR);
    DDRB |= MOTOR;
    DDRD |= RED | YELLOW | GREEN | BUZZER;
    PORTD |= STOP | DOOR;
    PORTB |= START | TOOL;

    TCCR0A = _BV(WGM01);
    TCCR0B = _BV(CS01) | _BV(CS00);
    OCR0A = F_CPU / 64 / 1000 - 1;
    TIMSK0 = _BV(OCIE0A);

    lcd_begin();

    PCMSK2 = STOP | DOOR;
    PCICR = _BV(PCIE2);

    Machine machine(motor_mark == MOTOR_WAS_ON ? Reason::Restarted : Reason::None);
    motor_mark = 0;

    wdt_enable(WDTO_250MS);
    sei();

    for (;;) {
        const Outputs out = machine.step(read_inputs(), now());
        drive_motor(out.motor);
        set(PORTD, RED, out.red);
        set(PORTD, YELLOW, out.yellow);
        set(PORTD, GREEN, out.green);
        set(PORTD, BUZZER, out.buzzer);

        const Text text = describe(machine);
        lcd_show(text.top, text.bottom);
        lcd_tick();
        wdt_reset();
    }
}
