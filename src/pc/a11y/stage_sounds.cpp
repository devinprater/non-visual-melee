/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "stage_sounds.hpp"
#include "pc/pc.h"
#include <algorithm>
#include <array>
#include <string>

namespace a11y {

namespace {

/* lbaudio_ax.c's ssm_files from castle.ssm to pstadium.ssm. */
constexpr std::array<std::string_view, kLastStageBank - kFirstStageBank + 1> kStageBanks{"castle",
    "corneria", "greatbay", "kongo", "mutecity", "onett", "zebes", "garden", "klaid", "greens",
    "venom", "bigblue", "fourside", "pupupu", "pstadium"};

/* The engine's voice pool: no more can play at once, so with ended voices
 * let go each tick a live voice never meets this cap. */
constexpr std::size_t kMostTracked = 0x60;

}  // namespace

bool is_stage_bank(int bank) {
    return bank >= kFirstStageBank && bank <= kLastStageBank;
}

std::string_view stage_bank_name(int bank) {
    return is_stage_bank(bank) ? kStageBanks[static_cast<std::size_t>(bank - kFirstStageBank)] :
                                 std::string_view{};
}

bool StageSounds::started(bool mute, int voice, int bank, std::uint8_t* volume) {
    if (!is_stage_bank(bank)) {
        return false;
    }
    /* Full, with more voices started since the tick than the engine holds:
     * those that ended since go first, and only then the oldest, a
     * backstop a live voice should never reach. */
    if (m_voices.size() >= kMostTracked) {
        let_go_of_ended();
    }
    if (m_voices.size() >= kMostTracked) {
        m_voices.erase(m_voices.begin());
    }
    m_voices.push_back(Tracked{voice, *volume, mute});
    if (!mute) {
        return false;
    }
    const std::string name(stage_bank_name(bank));
    pc_log_line("[a11y] sfx muted: stage %s volume %d", name.c_str(), *volume);
    *volume = 0;
    return true;
}

void StageSounds::tick(bool mute) {
    let_go_of_ended();
    /* A voice that ends between the check and its call is found ended by
     * the setter, and let go too. */
    std::erase_if(m_voices, [&](Tracked& t) {
        if (mute) {
            /* Held at 0, a sound that began before the switch went off
             * included: the stage's own code may have faded it up since. */
            t.muted = true;
            return !m_engine.set_volume(t.voice, 0);
        }
        if (!t.muted) {
            /* Playing as the game made it: left alone. */
            return false;
        }
        t.muted = false;
        return !m_engine.set_volume(t.voice, t.volume);
    });
}

void StageSounds::let_go_of_ended() {
    /* With the switch on no setter is called, so the engine's check is the
     * only way a voice is found ended: without it a loop that started with
     * the match would be pushed out by the cap while still playing, and no
     * longer muted when the switch goes off. */
    std::erase_if(m_voices, [&](const Tracked& t) { return !m_engine.live(t.voice); });
}

std::size_t StageSounds::muted() const {
    return static_cast<std::size_t>(
        std::count_if(m_voices.begin(), m_voices.end(), [](const Tracked& t) { return t.muted; }));
}

}  // namespace a11y
