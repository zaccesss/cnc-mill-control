#pragma once
#include <stdint.h>

#include "settled.hpp"

// the rules of the machine, with no hardware in them so they can be tested on a computer

constexpr uint32_t CUT_MS = 10000;
constexpr uint32_t RUN_DOWN_MS = 5000;
constexpr uint32_t ALARM_MS = 2000;
constexpr uint32_t SETTLE_MS = 20;
// a motor draws a surge for a moment as it starts so the tool signal has to last longer than that
constexpr uint32_t TOOL_FAULT_MS = 150;

enum class State : uint8_t {
    OpenDoor,  // the door has not been opened since power-on or the last stop
    CloseDoor, // the door is open
    Ready,
    Cutting,
    RunDown, // the motor is off and the door has to stay closed a little longer
    Stopped, // latched until a person resets it
};

enum class Reason : uint8_t {
    None,
    EmergencyStop,
    DoorOpened,
    ToolFault, // the motor drew too much current: a broken or jammed tool
    Restarted, // the board reset itself while the motor was on
};

struct Inputs {
    bool emergency_stop;
    bool door_open;
    bool start;
    bool tool_fault;
};

struct Outputs {
    bool motor;
    bool red;
    bool yellow;
    bool green;
    bool buzzer;
};

class Machine {
public:
    explicit Machine(Reason stopped_because = Reason::None);

    Outputs step(const Inputs &in, uint32_t now);

    State state() const { return state_; }
    Reason reason() const { return reason_; }
    bool can_reset() const { return can_reset_; }
    uint8_t seconds_left() const { return seconds_left_; }

private:
    void enter(State next, uint32_t now);
    void stop(Reason why, uint32_t now);
    bool pressed_start(bool raw, uint32_t now);
    void count_down(uint32_t length, uint32_t now);

    State state_;
    Reason reason_;
    uint32_t entered_ = 0;
    uint8_t seconds_left_ = 0;
    bool can_reset_ = false;
    bool start_was_released_ = false;
    Settled start_{true};
    Settled stop_button_{true};
    Settled door_{true};
    Settled tool_{false};
};

// two lines of 16 characters for the display
struct Text {
    char top[17];
    char bottom[17];
};

Text describe(const Machine &machine);
