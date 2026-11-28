/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "home_run_speech.hpp"
#include "distance_words.hpp"
#include "sentences.hpp"

namespace a11y {

void HomeRunSpeech::scene_entered() {
    m_done = false;
    m_said = 0;
    m_said_at.reset();
}

void HomeRunSpeech::tick(
    const A11yHomeRun& contest, const MatchAnnouncementValues& values, Clock::time_point now) {
    if (!contest.match || m_done) {
        return;
    }
    if (contest.final) {
        /* The big panel comes up: the result cuts off the last distance. */
        m_done = true;
        m_speech.announce(result(contest), Mode::interrupt);
        return;
    }
    if (!values.on || !values.home_run_distance || contest.paused) {
        return;
    }
    if (contest.tenths == 0 || contest.tenths == m_said) {
        /* On the platform, or the meter still since the last said. */
        return;
    }
    if (m_said_at.has_value() && now - *m_said_at < values.distance_pace) {
        return;
    }
    m_said = contest.tenths;
    m_said_at = now;
    m_speech.announce(tenths_number(contest.tenths), Mode::interrupt);
}

std::string HomeRunSpeech::result(const A11yHomeRun& contest) {
    if (contest.no_distance) {
        return "No Distance.";
    }
    /* distance_words ends with the unit's label, "Ft." ending the
     * sentence itself; metres take the full stop. */
    std::string text = distance_words(contest.tenths, contest.unit);
    if (contest.new_record) {
        add_sentence(text, "New record");
    }
    end_sentence(text);
    return text;
}

}  // namespace a11y
