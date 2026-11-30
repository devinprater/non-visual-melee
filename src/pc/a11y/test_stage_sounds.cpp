/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Stage sounds against a fake engine: the stages' banks and the banks
 * around them; a stage's sound muted as it starts and held at 0 each tick,
 * a fighter's or the game's own left alone, nothing muted with the switch
 * on, one left playing while on muted once it goes off, each muted voice
 * given its volume back when it is switched on again,
 * and a voice that has ended let go: found by the setter, or by the
 * engine's check at the next tick with no setter called. A loop started
 * with the match outlives many short stage sounds past the cap, and is
 * still muted when the switch goes off. Supplies its own pc_log_line. */
#include "stage_sounds.hpp"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <map>

extern "C" void pc_log_line(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}

namespace {

using a11y::StageSounds;

constexpr int kCorneria = 35;
constexpr int kMain = 0;
constexpr int kGanon = 30;

void test_banks() {
    assert(!a11y::is_stage_bank(kMain));
    assert(!a11y::is_stage_bank(kGanon));
    assert(!a11y::is_stage_bank(33)); /* kirbytm.ssm */
    assert(a11y::is_stage_bank(34));
    assert(a11y::is_stage_bank(kCorneria));
    assert(a11y::is_stage_bank(48));
    assert(!a11y::is_stage_bank(49)); /* 1padv.ssm */
    assert(!a11y::is_stage_bank(55)); /* none */
    assert(a11y::stage_bank_name(kCorneria) == "corneria");
    assert(a11y::stage_bank_name(48) == "pstadium");
    assert(a11y::stage_bank_name(kMain).empty());
}

/* A fake engine: each voice's volume as last set, the voices that have
 * ended, and how many times a volume was set. */
struct Engine {
    std::map<int, std::uint8_t> volumes;
    std::map<int, bool> ended;
    int sets = 0;

    StageSounds::Engine calls() {
        return StageSounds::Engine{
            [this](int voice, std::uint8_t volume) {
                sets++;
                if (ended[voice]) {
                    return false;
                }
                volumes[voice] = volume;
                return true;
            },
            [this](int voice) { return !ended[voice]; },
        };
    }
};

void test_mute() {
    Engine engine;
    StageSounds stage(engine.calls());

    /* On: nothing muted. The voice then ends unheard by the switch. */
    std::uint8_t volume = 200;
    assert(!stage.started(false, 1, kCorneria, &volume));
    assert(volume == 200 && stage.muted() == 0);
    engine.ended[1] = true;

    /* Off: a stage's sound starts at 0; a fighter's and the game's own
     * play on. */
    assert(stage.started(true, 2, kCorneria, &volume));
    assert(volume == 0 && stage.muted() == 1);
    volume = 200;
    assert(!stage.started(true, 3, kGanon, &volume));
    assert(!stage.started(true, 4, kMain, &volume));
    assert(volume == 200);

    /* The stage fades it up; the tick holds it at 0. */
    engine.volumes[2] = 180;
    stage.tick(true);
    assert(engine.volumes[2] == 0);

    /* Ended: let go. */
    volume = 150;
    stage.started(true, 5, kCorneria, &volume);
    engine.ended[2] = true;
    stage.tick(true);
    assert(stage.muted() == 1);

    /* Switched on: the one still playing gets its own volume back. */
    stage.tick(false);
    assert(engine.volumes[5] == 150);
    assert(stage.muted() == 0);

    /* A stage's sound left playing while on is muted once the switch goes
     * off, and given back when it comes on again; the game's own sound is
     * never touched. */
    volume = 120;
    assert(!stage.started(false, 6, kCorneria, &volume));
    assert(!stage.started(false, 7, kMain, &volume));
    assert(volume == 120);
    stage.tick(false);
    assert(engine.volumes.count(6) == 0);
    stage.tick(true);
    assert(engine.volumes[6] == 0 && engine.volumes.count(7) == 0);
    stage.tick(false);
    assert(engine.volumes[6] == 120);
}

/* Ended voices are let go at the next tick by the engine's check, with
 * no setter called: with the switch on nothing else would ever let them
 * go. */
void test_let_go_of_ended() {
    Engine engine;
    StageSounds stage(engine.calls());
    std::uint8_t volume = 200;
    stage.started(false, 1, kCorneria, &volume);
    stage.started(false, 2, kCorneria, &volume);
    assert(stage.tracked() == 2);
    engine.ended[1] = true;
    stage.tick(false);
    assert(stage.tracked() == 1);
    assert(engine.sets == 0);

    /* Muted, likewise: let go before the tick would set it. */
    stage.started(true, 3, kCorneria, &volume);
    engine.ended[2] = true;
    engine.ended[3] = true;
    stage.tick(true);
    assert(stage.tracked() == 0 && stage.muted() == 0);
    assert(engine.sets == 0);
}

/* A loop that started with the match (Pokémon Stadium's crowd) outlives
 * far more short stage sounds than the engine has voices, and is still
 * muted when the switch goes off. */
void test_long_loop_outlives_the_cap() {
    Engine engine;
    StageSounds stage(engine.calls());
    constexpr int kLoop = 1;
    std::uint8_t volume = 170;
    stage.started(false, kLoop, kCorneria, &volume);
    for (int voice = 2; voice < 2 + 3 * 0x60; voice++) {
        volume = 200;
        stage.started(false, voice, kCorneria, &volume);
        stage.tick(false);
        engine.ended[voice] = true;
    }
    stage.tick(false);
    assert(stage.tracked() == 1);
    stage.tick(true);
    assert(engine.volumes[kLoop] == 0 && stage.muted() == 1);
    stage.tick(false);
    assert(engine.volumes[kLoop] == 170);

    /* The cap still holds as a backstop, past the engine's pool of live
     * voices. */
    for (int voice = 1000; voice < 1000 + 0x61; voice++) {
        stage.started(false, voice, kCorneria, &volume);
    }
    assert(stage.tracked() == 0x60);
}

}  // namespace

int main() {
    test_banks();
    test_mute();
    test_let_go_of_ended();
    test_long_loop_outlives_the_cap();
    std::cout << "stage_sounds: all tests passed\n";
    return 0;
}
