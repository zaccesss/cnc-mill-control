#include <cstring>

#include "../src/machine.hpp"
#include "check.hpp"

namespace {

struct Bench {
    explicit Bench(Reason reason = Reason::None, uint32_t start = 0) : machine(reason), now(start) {}

    Machine machine;
    Inputs in{false, false, false, false};
    Outputs out{};
    uint32_t now;

    void run(uint32_t ms) {
        for (uint32_t i = 0; i < ms; i++) {
            out = machine.step(in, now++);
            // true in every state of every test
            CHECK(!out.motor || (!in.door_open && !in.emergency_stop));
            CHECK(out.red + out.yellow + out.green == 1);
            const Text text = describe(machine);
            CHECK(std::strlen(text.top) <= 16 && std::strlen(text.bottom) <= 16);
        }
    }
    void press_start() {
        in.start = true;
        run(50);
        in.start = false;
        run(50);
    }
    void to_ready() {
        run(50);
        in.door_open = true;
        run(50);
        in.door_open = false;
        run(50);
    }
    bool is(State state) const { return machine.state() == state; }
};

void door_has_to_open_and_close_first() {
    Bench b;
    b.run(50);
    b.press_start();
    CHECK(b.is(State::OpenDoor));
    b.in.door_open = true;
    b.run(50);
    b.press_start();
    CHECK(b.is(State::CloseDoor));
    CHECK(b.out.red);
    b.in.door_open = false;
    b.run(50);
    CHECK(b.is(State::Ready));
    CHECK(b.out.green);
}

void cut_lasts_ten_seconds() {
    Bench b;
    b.to_ready();
    b.in.start = true;
    while (!b.out.motor) {
        b.run(1);
    }
    b.in.start = false;
    uint32_t on = 0;
    while (b.out.motor) {
        on++;
        b.run(1);
    }
    CHECK(on == CUT_MS);
    CHECK(b.is(State::RunDown));
    b.run(RUN_DOWN_MS - 2);
    CHECK(b.is(State::RunDown));
    b.run(5);
    CHECK(b.is(State::Ready));
}

void stop_acts_at_once_and_stays() {
    Bench b;
    b.to_ready();
    b.press_start();
    CHECK(b.out.motor);
    b.in.emergency_stop = true;
    b.run(1);
    CHECK(!b.out.motor);
    CHECK(b.out.buzzer);
    CHECK(b.machine.reason() == Reason::EmergencyStop);
    b.run(ALARM_MS);
    CHECK(!b.out.buzzer);
    b.press_start();
    CHECK(b.is(State::Stopped));
    b.in.emergency_stop = false;
    b.run(60000);
    CHECK(b.is(State::Stopped));
    b.press_start();
    CHECK(b.is(State::OpenDoor));
}

void a_one_millisecond_press_still_stops() {
    Bench b;
    b.to_ready();
    b.press_start();
    b.in.emergency_stop = true;
    b.run(1);
    b.in.emergency_stop = false;
    b.run(100);
    CHECK(b.is(State::Stopped));
}

void one_press_never_resets_and_starts() {
    Bench b;
    b.to_ready();
    b.press_start();
    b.in.emergency_stop = true;
    b.run(10);
    b.in.emergency_stop = false;
    b.run(50);
    b.in.start = true;
    b.run(5000);
    b.in.door_open = true;
    b.run(100);
    b.in.door_open = false;
    b.run(5000);
    CHECK(b.is(State::Ready));
    CHECK(!b.out.motor);
}

void door_stops_the_cut_and_the_run_down() {
    Bench cut;
    cut.to_ready();
    cut.press_start();
    cut.in.door_open = true;
    cut.run(1);
    CHECK(!cut.out.motor);
    CHECK(cut.machine.reason() == Reason::DoorOpened);

    Bench down;
    down.to_ready();
    down.press_start();
    down.run(CUT_MS);
    CHECK(down.is(State::RunDown));
    down.in.door_open = true;
    down.run(1);
    CHECK(down.is(State::Stopped));
}

void stuck_start_button_never_starts() {
    Bench b;
    b.in.start = true;
    b.to_ready();
    b.run(20000);
    CHECK(b.is(State::Ready));
}

void restart_in_a_cut_needs_a_reset() {
    Bench b(Reason::Restarted);
    b.to_ready();
    CHECK(b.is(State::Stopped));
    CHECK(std::strcmp(describe(b.machine).top, "Board restarted") == 0);
    b.press_start();
    CHECK(!b.is(State::Stopped));
}

void broken_tool_stops_the_cut_and_stays() {
    Bench b;
    b.to_ready();
    b.press_start();
    b.in.tool_fault = true;
    b.run(TOOL_FAULT_MS);
    CHECK(b.out.motor);
    b.run(1);
    CHECK(!b.out.motor);
    CHECK(b.out.buzzer);
    CHECK(b.machine.reason() == Reason::ToolFault);
    CHECK(std::strcmp(describe(b.machine).bottom, "Check the tool") == 0);
    b.press_start();
    CHECK(b.is(State::Stopped));
    b.in.tool_fault = false;
    b.run(TOOL_FAULT_MS + 1);
    CHECK(b.is(State::Stopped));
    b.press_start();
    CHECK(b.is(State::OpenDoor));
}

void starting_surge_is_not_a_broken_tool() {
    Bench b;
    b.to_ready();
    b.press_start();
    b.in.tool_fault = true;
    b.run(TOOL_FAULT_MS - 1);
    b.in.tool_fault = false;
    b.run(1000);
    CHECK(b.out.motor);
}

void broken_tool_wire_blocks_a_start() {
    Bench b;
    b.in.tool_fault = true;
    b.to_ready();
    b.run(200);
    b.press_start();
    CHECK(b.is(State::Stopped));
    CHECK(!b.out.motor);
}

void emergency_stop_outranks_a_broken_tool() {
    Bench b;
    b.to_ready();
    b.press_start();
    b.in.tool_fault = true;
    b.run(300);
    b.in.emergency_stop = true;
    b.run(1);
    CHECK(b.machine.reason() == Reason::EmergencyStop);
}

void clock_can_wrap_round() {
    // the millisecond count goes back to zero after 49.7 days
    Bench b(Reason::None, UINT32_MAX - 4000);
    b.to_ready();
    b.press_start();
    b.run(CUT_MS - 200);
    CHECK(b.out.motor);
    b.run(300);
    CHECK(!b.out.motor);
}

} // namespace

int main() {
    door_has_to_open_and_close_first();
    cut_lasts_ten_seconds();
    stop_acts_at_once_and_stays();
    a_one_millisecond_press_still_stops();
    one_press_never_resets_and_starts();
    door_stops_the_cut_and_the_run_down();
    stuck_start_button_never_starts();
    restart_in_a_cut_needs_a_reset();
    broken_tool_stops_the_cut_and_stays();
    starting_surge_is_not_a_broken_tool();
    broken_tool_wire_blocks_a_start();
    emergency_stop_outranks_a_broken_tool();
    clock_can_wrap_round();
    return report("rules");
}
