#include "board.hpp"
#include "check.hpp"

// runs the real program on a simulated Uno, pressing its pins and reading its display

namespace {

enum Pin { Red = 2, Yellow = 3, Green = 4, Buzzer = 5, Stop = 6, Door = 7, Tool = 8, Start = 9, Motor = 10 };

void press(Board &board, int pin) {
    board.set(pin, true);
    board.run_ms(50);
    board.set(pin, false);
    board.run_ms(50);
}

void idle_inputs(Board &board) {
    board.set(Stop, false);
    board.set(Door, false);
    board.set(Start, false);
    board.set(Tool, false);
}

void to_ready(Board &board) {
    board.set(Door, true);
    board.run_ms(100);
    board.set(Door, false);
    board.run_ms(100);
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        return 2;
    }
    Board board(argv[1]);
    idle_inputs(board);
    board.run_ms(200);
    CHECK(board.line(0) == "Not ready");
    CHECK(board.line(1) == "Open the door");
    CHECK(board.get(Red) && !board.get(Motor));

    board.set(Door, true);
    board.run_ms(100);
    CHECK(board.line(0) == "Door open");
    board.set(Door, false);
    board.run_ms(100);
    CHECK(board.line(0) == "Ready");
    CHECK(board.get(Green));

    // a full cycle, timed on the motor pin
    board.set(Start, true);
    board.wait(Motor, true, 16000 * 100);
    board.set(Start, false);
    const double cut = board.wait(Motor, false, 16000ull * 12000) / 16000.0;
    std::printf("motor on for %.1f ms\n", cut);
    CHECK(cut > 9990 && cut < 10010);
    board.run_ms(100);
    CHECK(board.line(0) == "Cycle complete");
    CHECK(board.line(1) == "Keep shut  5 s");
    board.run_ms(5000);
    CHECK(board.line(0) == "Ready");

    // the slowest answer to the stop button, tried at many points of the loop
    uint64_t slowest = 0;
    for (int i = 0; i < 60; i++) {
        press(board, Start);
        CHECK(board.get(Motor));
        board.run_cycles(static_cast<uint64_t>(i) * 131);
        board.set(Stop, true);
        const uint64_t took = board.wait(Motor, false, 16000);
        slowest = took > slowest ? took : slowest;
        board.run_ms(5);
        CHECK(!board.get(Motor));
        CHECK(board.get(Red) && board.get(Buzzer));
        board.set(Stop, false);
        board.run_ms(50);
        press(board, Start); // resets
        CHECK(!board.get(Motor));
        to_ready(board);
    }
    std::printf("slowest stop %.2f us\n", slowest / 16.0);
    CHECK(slowest < 16 * 100);

    // the door opening for 10 us is enough
    press(board, Start);
    board.set(Door, true);
    board.run_cycles(160);
    board.set(Door, false);
    board.run_ms(50);
    CHECK(!board.get(Motor));
    CHECK(board.line(0) == "Door opened");
    CHECK(board.line(1) == "Start to reset");
    press(board, Start);
    to_ready(board);

    // a broken tool, seen as too much motor current
    press(board, Start);
    CHECK(board.get(Motor));
    board.set(Tool, true);
    const double broke = board.wait(Motor, false, 16000ull * 1000) / 16000.0;
    std::printf("tool fault took the motor off after %.0f ms\n", broke);
    CHECK(broke > 145 && broke < 160);
    board.run_ms(100);
    CHECK(board.line(0) == "Tool fault");
    CHECK(board.line(1) == "Check the tool");
    board.set(Tool, false);
    board.run_ms(200);
    CHECK(board.line(1) == "Start to reset");
    press(board, Start);
    to_ready(board);

    // a main loop that hangs is caught by the watchdog, which leaves the machine stopped
    press(board, Start);
    CHECK(board.get(Motor));
    board.hang();
    const double caught = board.wait(Motor, false, 16000ull * 1000) / 16000.0;
    std::printf("watchdog took the motor off after %.0f ms\n", caught);
    CHECK(caught < 300);
    idle_inputs(board);
    board.run_ms(300);
    CHECK(!board.get(Motor));
    CHECK(board.line(0) == "Board restarted");

    return report("board");
}
