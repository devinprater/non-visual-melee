/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The Home-Run Contest's match (.scratch/home-run-contest/spec.md, "Distance
 * announcements" and "The contest result"; primer
 * docs/a11y/gameplay-state.md, "The Home-Run Contest"), read once a tick
 * from a snapshot (A11yHomeRun) and touching no game state itself.
 *
 * Distance announcements say the distance meter's number as Sandbag flies,
 * on the screen reader, each interrupting the one before: "22.3", the unit
 * left for the result. The first comes on the tick the meter leaves 0, then
 * at most one a pace, the meter's value then, skipped while it is the value
 * said last; so after a pace with no change the next change is said at
 * once. Paused, nothing is said; from the unpause they go on as before. They
 * end at the contest result.
 *
 * The contest result is said once per attempt on the tick it is final, on
 * the screen reader, interrupting: "22.3 Ft.", "22.3 Ft. New record." when
 * the game decides the high score was beaten, or "No Distance." It is said
 * whatever the switches say; the distance announcements have their own
 * switch, under Match announcements. Game thread only. */
#pragma once
#include "game_access.h"
#include "match_announcer.hpp"
#include "speech.hpp"
#include <chrono>
#include <optional>
#include <string>

namespace a11y {

using Clock = std::chrono::steady_clock;

class HomeRunSpeech {
public:
    /* speech must outlive this. */
    explicit HomeRunSpeech(Speech& speech) : m_speech(speech) {}

    /* A scene was entered: each attempt is a scene of its own, a retry's
     * included, and starts afresh. */
    void scene_entered();

    /* The contest after a tick, with the values in force and the time it
     * was read. */
    void tick(
        const A11yHomeRun& contest, const MatchAnnouncementValues& values, Clock::time_point now);

    /* The contest result's words for a final snapshot. */
    static std::string result(const A11yHomeRun& contest);

private:
    Speech& m_speech;
    /* The result has been said: nothing more this attempt. */
    bool m_done = false;
    /* The last distance said, in the meter's tenths, and when; 0 and none
     * before the first. */
    int m_said = 0;
    std::optional<Clock::time_point> m_said_at;
};

}  // namespace a11y
