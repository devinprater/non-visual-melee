/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The Home-Run Contest's distance announcements and result against
 * hand-written snapshots of the contest and a fake clock, over a fake screen
 * reader bridge. Links home_run_speech.cpp and speech.cpp only, so this file
 * supplies the pc_log_line that main.c normally provides. */
#include "distance_words.hpp"
#include "home_run_speech.hpp"
#include "speech.hpp"
#include <cassert>
#include <cstdarg>
#include <cstdio>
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
    a11y::HomeRunSpeech home_run{speech};
    a11y::MatchAnnouncementValues values;
    /* The contest's match as its init leaves it: Sandbag on the platform,
     * the meter at 0.0 Ft. */
    A11yHomeRun contest{};
    /* The fake clock: a tick is a sixtieth of a second. */
    static constexpr std::chrono::microseconds kTick{16667};
    a11y::Clock::time_point now = a11y::Clock::time_point{} + std::chrono::hours(1);

    Fixture() {
        speech.init();
        contest.match = true;
        contest.unit = A11Y_FEET;
        home_run.scene_entered();
    }

    /* Runs n ticks of the contest as it stands and returns what they said,
     * clearing it. */
    Outputs ticks(int n = 1) {
        for (int i = 0; i < n; i++) {
            now += kTick;
            home_run.tick(contest, values, now);
        }
        Outputs said = std::move(outputs);
        outputs.clear();
        return said;
    }

    /* The ticks in the pace, rounded up. */
    int pace_ticks() const {
        return static_cast<int>(
            (std::chrono::duration_cast<std::chrono::microseconds>(values.distance_pace) + kTick -
                std::chrono::microseconds(1)) /
            kTick);
    }

    /* The meter at tenths for one tick. */
    Outputs meter(int tenths) {
        contest.tenths = tenths;
        return ticks();
    }

    /* Sandbag flies, the meter rising by a tenth a tick for n ticks; returns
     * what was said. */
    Outputs fly(int n) {
        Outputs said;
        for (int i = 0; i < n; i++) {
            contest.tenths++;
            for (const Output& output : ticks()) {
                said.push_back(output);
            }
        }
        return said;
    }

    Outputs final_result(bool new_record = false, bool no_distance = false) {
        contest.final = true;
        contest.new_record = new_record;
        contest.no_distance = no_distance;
        return ticks();
    }
};

Outputs interrupt(const std::string& text) {
    return {{text, true}};
}

/* Nothing while Sandbag is on the platform; the first value off it is said
 * at once, then at most one a pace, each the meter's value then. */
void start_at_the_first_value_then_the_pace() {
    Fixture f;
    assert(f.ticks(120).empty());
    assert((f.meter(3) == interrupt("0.3")));
    const int pace = f.pace_ticks();
    /* Rising every tick: the next comes once the pace has passed. */
    Outputs said = f.fly(pace - 1);
    assert(said.empty());
    said = f.fly(1);
    assert((said == interrupt(a11y::tenths_number(3 + pace))));
    said = f.fly(pace);
    assert(said.size() == 1 && said[0].interrupt);
    assert(said[0].text == a11y::tenths_number(3 + 2 * pace));
}

/* A value unchanged since the last said is skipped, however long it holds;
 * once it moves after the pace, it is said on that tick. */
void unchanged_value_skipped() {
    Fixture f;
    assert((f.meter(104) == interrupt("10.4")));
    assert(f.ticks(f.pace_ticks() * 4).empty());
    assert((f.meter(105) == interrupt("10.5")));
    /* Back and forth within the pace: only once it has passed. */
    assert(f.meter(106).empty());
    assert(f.meter(105).empty());
    f.ticks(f.pace_ticks());
    /* Still 10.5, the value said last: nothing. */
    assert(f.ticks().empty());
    assert((f.meter(223) == interrupt("22.3")));
}

/* Paused, nothing; on the unpause they go on, the value moved since the
 * last said coming at once. */
void silent_while_paused() {
    Fixture f;
    assert((f.meter(50) == interrupt("5.0")));
    f.contest.paused = true;
    assert(f.ticks(f.pace_ticks() * 3).empty());
    /* The meter moves while paused only if the game moves it; either way
     * nothing is said until the unpause. */
    f.contest.tenths = 51;
    assert(f.ticks(10).empty());
    f.contest.paused = false;
    assert((f.ticks() == interrupt("5.1")));
}

/* The three results, each once, interrupting, and nothing after. */
void the_results() {
    {
        Fixture f;
        f.meter(104);
        f.ticks(f.pace_ticks());
        assert((f.final_result() == interrupt("10.4 Ft.")));
        assert(f.ticks(240).empty());
        /* The meter cannot move after the result, but nothing would follow
         * it if it did. */
        f.contest.tenths = 300;
        assert(f.ticks(60).empty());
    }
    {
        Fixture f;
        f.meter(104);
        f.ticks(f.pace_ticks());
        f.meter(223);
        assert((f.final_result(true) == interrupt("22.3 Ft. New record.")));
        assert(f.ticks(240).empty());
    }
    {
        /* Sandbag never left the platform. */
        Fixture f;
        f.ticks(600);
        assert((f.final_result(false, true) == interrupt("No Distance.")));
        assert(f.ticks(240).empty());
    }
}

/* The result is said on the tick it comes, cutting off the distances: none
 * owed is said on that tick or after. */
void result_ends_the_distances() {
    Fixture f;
    f.meter(100);
    f.ticks(f.pace_ticks());
    f.contest.tenths = 104;
    assert((f.final_result() == interrupt("10.4 Ft.")));
}

/* Metres, on a saved language other than US: the unit takes its full
 * stop. */
void the_result_in_metres() {
    Fixture f;
    f.contest.unit = A11Y_METRES;
    assert((f.meter(32) == interrupt("3.2")));
    assert((f.final_result() == interrupt("3.2 m.")));
    Fixture g;
    g.contest.unit = A11Y_METRES;
    g.meter(32);
    assert((g.final_result(true) == interrupt("3.2 m. New record.")));
}

/* A retry is a new scene: the next attempt starts afresh, its result said
 * again and its first value at once. */
void a_retry_starts_afresh() {
    Fixture f;
    f.meter(104);
    f.final_result();
    f.home_run.scene_entered();
    f.contest = A11yHomeRun{};
    f.contest.match = true;
    assert(f.ticks(60).empty());
    assert((f.meter(104) == interrupt("10.4")));
    assert((f.final_result() == interrupt("10.4 Ft.")));
}

/* Outside the contest's match the snapshot says so, and nothing is said,
 * though the contest state still holds the last attempt's final result, as
 * it does on character select. */
void nothing_outside_the_match() {
    Fixture f;
    f.contest.match = false;
    f.contest.tenths = 104;
    f.contest.final = true;
    assert(f.ticks(60).empty());
}

/* With the switch off, or Match announcements off, no distance is said;
 * the result still is. Turned on mid-flight, the distances go on. */
void the_switches() {
    Fixture f;
    f.values.home_run_distance = false;
    assert(f.fly(f.pace_ticks() * 3).empty());
    f.values.home_run_distance = true;
    assert(f.fly(1).size() == 1);
    f.values.home_run_distance = false;
    assert(f.fly(f.pace_ticks() * 3).empty());
    assert(f.final_result(true).size() == 1);

    Fixture g;
    g.values.on = false;
    assert(g.fly(g.pace_ticks() * 3).empty());
    g.contest.tenths = 104;
    assert((g.final_result() == interrupt("10.4 Ft.")));
}

/* The pace is read live. */
void the_pace_is_live() {
    Fixture f;
    f.values.distance_pace = std::chrono::milliseconds(500);
    assert(f.meter(10).size() == 1);
    assert(f.fly(f.pace_ticks() - 1).empty());
    assert(f.fly(1).size() == 1);
}

}  // namespace

extern "C" void pc_log_line(const char* fmt, ...) {
    (void)fmt;
}

int main() {
    start_at_the_first_value_then_the_pace();
    unchanged_value_skipped();
    silent_while_paused();
    the_results();
    result_ends_the_distances();
    the_result_in_metres();
    a_retry_starts_afresh();
    nothing_outside_the_match();
    the_switches();
    the_pace_is_live();
    std::cout << "home_run_speech: all tests passed\n";
    return 0;
}
