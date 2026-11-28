/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pause screen of the single-player modes (.scratch/home-run-contest/
 * spec.md, "The pause screen"; primer docs/a11y/native-menus.md, "The pause
 * screen"), said from the pc_a11y_match_paused hook as the pause takes hold.
 *
 * The game draws the screen as pictures: "P1 Pause", the stick icon and the
 * hints its rules turn on. This says "Paused." and the hints in the game's
 * words with the keys spelt out, on the screen reader, interrupting:
 * "Paused. Z, retry. L+R+A+Start, reset." "P1" and the stick are left out:
 * only controller 1 can pause these modes, and the stick turns the camera.
 *
 * Silent in every other mode (VS and online, issue 06) and where the game
 * draws no pause screen (Training, whose menu has its own reader). Unpausing,
 * Retry and leaving say nothing here: no hook reaches this for them. Game
 * thread only. */
#pragma once
#include "speech.hpp"
#include <string>

namespace a11y {

/* The hint bits as gm_801A0FEC (gmpause.c) takes them, and the hook hands
 * them over. With none the game hides the whole screen, "P1 Pause" too, as
 * it does under rule x3_6, for which the hook hands over none. */
inline constexpr int kPauseHintReset = 1; /* "L+R+A+ST RESET", rule x3_5 */
inline constexpr int kPauseHintRetry = 2; /* "Z RETRY", rule x3_3 */
inline constexpr int kPauseHintStick = 4; /* the stick icon, rule x3_1 */

class PauseSpeech {
public:
    /* speech must outlive this. */
    explicit PauseSpeech(Speech& speech) : m_speech(speech) {}

    /* The match was paused: single_player is the game's own single-player
     * check (gm_IsCurrently1PMode_inline), hints the bits drawn, 0 for no
     * pause screen. */
    void paused(bool single_player, int hints);

    /* What a pause says, empty for nothing. */
    static std::string words(bool single_player, int hints);

private:
    Speech& m_speech;
};

}  // namespace a11y
