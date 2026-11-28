/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pause screen's words against the hint bits the hook hands over, over a
 * fake screen reader bridge. Links pause_speech.cpp and speech.cpp only, so
 * this file supplies the pc_log_line that main.c normally provides. */
#include "pause_speech.hpp"
#include "speech.hpp"
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Output {
    std::string text;
    bool interrupt;

    bool operator==(const Output&) const = default;
};

using Outputs = std::vector<Output>;

class FakeBridge final : public a11y::ScreenReaderBridge {
public:
    explicit FakeBridge(Outputs& outputs) : m_outputs(outputs) {}

    std::string init() override { return "Fake"; }
    void shutdown() override {}
    std::string output(std::string_view utf8, bool interrupt) override {
        m_outputs.push_back(Output{std::string(utf8), interrupt});
        return "";
    }

private:
    Outputs& m_outputs;
};

struct Fixture {
    Outputs outputs;
    a11y::Speech speech{a11y::Config{true, false}, std::make_unique<FakeBridge>(outputs)};
    a11y::PauseSpeech pause{speech};

    Fixture() { speech.init(); }

    /* A pause, and what it said, cleared. */
    Outputs paused(bool single_player, int hints) {
        pause.paused(single_player, hints);
        Outputs said = std::move(outputs);
        outputs.clear();
        return said;
    }
};

constexpr int kReset = a11y::kPauseHintReset;
constexpr int kRetry = a11y::kPauseHintRetry;
constexpr int kStick = a11y::kPauseHintStick;

Outputs interrupt(const std::string& text) {
    return {{text, true}};
}

/* The Home-Run Contest, Target Test, Multi-Man and Event Match: both hints,
 * Retry first, as the screen draws them; the stick is left out. */
void with_retry() {
    Fixture f;
    assert((f.paused(true, kStick | kRetry | kReset) ==
            interrupt("Paused. Z, retry. L+R+A+Start, reset.")));
    assert((f.paused(true, kRetry | kReset) == interrupt("Paused. Z, retry. L+R+A+Start, reset.")));
}

/* Classic, Adventure and All-Star: the reset hint alone. */
void reset_alone() {
    Fixture f;
    assert((f.paused(true, kStick | kReset) == interrupt("Paused. L+R+A+Start, reset.")));
    assert((f.paused(true, kReset) == interrupt("Paused. L+R+A+Start, reset.")));
}

/* The other combinations, which no mode uses today. */
void the_other_hints() {
    Fixture f;
    assert((f.paused(true, kStick | kRetry) == interrupt("Paused. Z, retry.")));
    assert((f.paused(true, kRetry) == interrupt("Paused. Z, retry.")));
    assert((f.paused(true, kStick) == interrupt("Paused.")));
}

/* A VS pause is issue 06's: silent whatever it draws. */
void vs_silent() {
    Fixture f;
    for (int hints = 0; hints <= (kStick | kRetry | kReset); hints++) {
        assert(f.paused(false, hints).empty());
    }
}

/* No hint, no pause screen: the game hides it all, as in Training, whose
 * menu has its own reader. */
void no_pause_screen_silent() {
    Fixture f;
    assert(f.paused(true, 0).empty());
    assert(a11y::PauseSpeech::words(true, 0).empty());
}

}  // namespace

extern "C" void pc_log_line(const char* fmt, ...) {
    (void)fmt;
}

int main() {
    with_retry();
    reset_alone();
    the_other_hints();
    vs_silent();
    no_pause_screen_silent();
    std::cout << "pause_speech: all tests passed\n";
    return 0;
}
