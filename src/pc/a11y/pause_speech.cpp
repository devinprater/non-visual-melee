/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "pause_speech.hpp"
#include "sentences.hpp"

namespace a11y {

void PauseSpeech::paused(bool single_player, int hints) {
    std::string text = words(single_player, hints);
    if (!text.empty()) {
        m_speech.announce(text, Mode::interrupt);
    }
}

std::string PauseSpeech::words(bool single_player, int hints) {
    if (!single_player || hints == 0) {
        /* VS, or no pause screen drawn. */
        return "";
    }
    /* In the screen's order, Retry left of reset; the game's "ST" is Start. */
    std::string text = "Paused";
    if ((hints & kPauseHintRetry) != 0) {
        add_sentence(text, "Z, retry");
    }
    if ((hints & kPauseHintReset) != 0) {
        add_sentence(text, "L+R+A+Start, reset");
    }
    end_sentence(text);
    return text;
}

}  // namespace a11y
