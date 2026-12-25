#include "machine.hpp"

#include <string.h>

Machine::Machine(Reason stopped_because)
    : state_(stopped_because == Reason::None ? State::OpenDoor : State::Stopped),
      reason_(stopped_because) {}

void Machine::enter(State next, uint32_t now) {
    state_ = next;
    entered_ = now;
    seconds_left_ = 0;
}

void Machine::stop(Reason why, uint32_t now) {
    // an emergency stop pressed during another stop takes over, never the other way round
    if (state_ == State::Stopped && (reason_ == Reason::EmergencyStop || why != Reason::EmergencyStop)) {
        return;
    }
    reason_ = why;
    enter(State::Stopped, now);
}

bool Machine::pressed_start(bool raw, uint32_t now) {
    if (!start_.update(raw, now, SETTLE_MS)) {
        start_was_released_ = true;
        return false;
    }
    // a button that is held or stuck counts once so one press can never reset and start
    const bool pressed = start_was_released_;
    start_was_released_ = false;
    return pressed;
}

void Machine::count_down(uint32_t length, uint32_t now) {
    const uint32_t gone = now - entered_;
    seconds_left_ = gone >= length ? 0 : static_cast<uint8_t>((length - gone + 999) / 1000);
}

Outputs Machine::step(const Inputs &in, uint32_t now) {
    const bool start = pressed_start(in.start, now);

    // anything that stops the machine acts on the first reading, only the way back waits to settle
    const bool stop_clear = !stop_button_.update(in.emergency_stop, now, SETTLE_MS) && !in.emergency_stop;
    const bool door_closed = !door_.update(in.door_open, now, SETTLE_MS) && !in.door_open;

    const bool tool_fault = tool_.update(in.tool_fault, now, TOOL_FAULT_MS);

    if (in.emergency_stop) {
        stop(Reason::EmergencyStop, now);
    } else if (in.door_open && (state_ == State::Cutting || state_ == State::RunDown)) {
        stop(Reason::DoorOpened, now);
    } else if (tool_fault) {
        // in every state so a broken wire shows up before a cut and not during one
        stop(Reason::ToolFault, now);
    }

    switch (state_) {
    case State::OpenDoor:
        if (in.door_open) {
            enter(State::CloseDoor, now);
        }
        break;
    case State::CloseDoor:
        if (door_closed) {
            enter(State::Ready, now);
        }
        break;
    case State::Ready:
        if (in.door_open) {
            enter(State::CloseDoor, now);
        } else if (start) {
            enter(State::Cutting, now);
            count_down(CUT_MS, now);
        }
        break;
    case State::Cutting:
        count_down(CUT_MS, now);
        if (now - entered_ >= CUT_MS) {
            enter(State::RunDown, now);
            count_down(RUN_DOWN_MS, now);
        }
        break;
    case State::RunDown:
        count_down(RUN_DOWN_MS, now);
        if (now - entered_ >= RUN_DOWN_MS) {
            enter(State::Ready, now);
        }
        break;
    case State::Stopped:
        if (stop_clear && !tool_fault && start) {
            reason_ = Reason::None;
            enter(State::OpenDoor, now);
        }
        break;
    }
    can_reset_ = state_ == State::Stopped && stop_clear && !tool_fault;

    Outputs out{};
    out.motor = state_ == State::Cutting;
    out.yellow = state_ == State::Cutting || state_ == State::RunDown;
    out.green = state_ == State::Ready;
    out.red = !out.yellow && !out.green;
    out.buzzer = state_ == State::Stopped && now - entered_ < ALARM_MS;
    return out;
}

namespace {

void put_seconds(char *line, uint8_t at, uint8_t seconds) {
    line[at] = seconds >= 10 ? static_cast<char>('0' + seconds / 10) : ' ';
    line[at + 1] = static_cast<char>('0' + seconds % 10);
}

} // namespace

Text describe(const Machine &machine) {
    Text text{};
    switch (machine.state()) {
    case State::OpenDoor:
        strcpy(text.top, "Not ready");
        strcpy(text.bottom, "Open the door");
        break;
    case State::CloseDoor:
        strcpy(text.top, "Door open");
        strcpy(text.bottom, "Close to start");
        break;
    case State::Ready:
        strcpy(text.top, "Ready");
        strcpy(text.bottom, "Press Start");
        break;
    case State::Cutting:
        strcpy(text.top, "Cutting");
        strcpy(text.bottom, "   s left");
        put_seconds(text.bottom, 0, machine.seconds_left());
        break;
    case State::RunDown:
        strcpy(text.top, "Cycle complete");
        strcpy(text.bottom, "Keep shut    s");
        put_seconds(text.bottom, 10, machine.seconds_left());
        break;
    case State::Stopped:
        strcpy(text.top, machine.reason() == Reason::EmergencyStop ? "Emergency stop"
                         : machine.reason() == Reason::DoorOpened  ? "Door opened"
                         : machine.reason() == Reason::ToolFault   ? "Tool fault"
                                                                   : "Board restarted");
        strcpy(text.bottom, machine.can_reset()                      ? "Start to reset"
                            : machine.reason() == Reason::ToolFault ? "Check the tool"
                                                                    : "Release the stop");
        break;
    }
    return text;
}
