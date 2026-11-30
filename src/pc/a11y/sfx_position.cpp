/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sfx_position.hpp"
#include "pc/pc.h"
#include "position_cue.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace a11y {

namespace {

/* The first track of each block of fighter tracks the game uses
 * (ft_0881.c: fp->player_idx * 2 + base + is_sub_fighter), 0x7E the hits a
 * fighter takes (ftColl_80078384 in ftcoll.c). */
constexpr std::array<int, 8> kTrackBases{0x1E, 0x2A, 0x36, 0x42, 0x4E, 0x5A, 0x72, 0x7E};
constexpr int kTracksPerBlock = A11Y_MATCH_SLOTS * 2;

/* A followed voice is panned again once its place has moved this far in
 * the engine's steps, so a still fighter's sounds are left alone. */
constexpr int kRepanStep = 2;

/* Its volume is set again once the volume its gain gives has moved this
 * far in the engine's steps (0 to 255). */
constexpr int kRevolumeStep = 2;

/* The engine's voice pool (AXDriver_804C45A0): no more can play at once,
 * so with ended voices let go each tick a live voice never meets this
 * cap. */
constexpr std::size_t kMostFollowed = 0x60;

/* A start's volume scaled by its place's gain. */
std::uint8_t scaled(std::uint8_t volume, float gain) {
    return static_cast<std::uint8_t>(
        std::clamp(std::lround(static_cast<float>(volume) * gain), 0L, 255L));
}

/* Logged per voice placed: its track, 0x00 for one named by
 * fighter_next. */
void log_placed(int track, SfxSource source, std::uint8_t volume, const SfxPlace& place) {
    pc_log_line("[a11y] sfx placed: track 0x%02X slot %d%s pan %d volume %d gain %.2f", track,
        source.slot, source.index == 1 ? " sub" : "", place.pan, volume, place.gain);
}

}  // namespace

std::optional<SfxSource> sfx_track_source(int track) {
    for (int base : kTrackBases) {
        const int offset = track - base;
        if (offset >= 0 && offset < kTracksPerBlock) {
            return SfxSource{offset / 2, offset % 2};
        }
    }
    return std::nullopt;
}

std::uint8_t sfx_engine_pan(float pan) {
    const float clamped = std::clamp(pan, -1.0f, 1.0f);
    /* 0x80 is the engine's centre: -1 reaches 0 and 1 reaches 0xFF. */
    const float scaled = clamped < 0.0f ? 128.0f * (1.0f + clamped) : 128.0f + 127.0f * clamped;
    return static_cast<std::uint8_t>(std::lround(scaled));
}

float sfx_distance_gain(float distance, const SfxMapping& mapping) {
    const float far_level = std::clamp(mapping.far_level, 0.0f, 1.0f);
    if (distance <= mapping.near_distance || far_level >= 1.0f) {
        return 1.0f;
    }
    if (distance >= mapping.far_distance || mapping.far_distance <= mapping.near_distance) {
        return far_level;
    }
    if (far_level <= 0.0f) {
        /* No decibel scale reaches silence: linear in the level instead. */
        return 1.0f -
               (distance - mapping.near_distance) / (mapping.far_distance - mapping.near_distance);
    }
    const float t =
        (distance - mapping.near_distance) / (mapping.far_distance - mapping.near_distance);
    return std::pow(far_level, t);
}

SfxPlace sfx_place(const A11yStageFrame& stage, float you_x, float you_y, float x, float y,
    const SfxMapping& mapping) {
    const float dx = x - you_x;
    const float dy = y - you_y;
    SfxPlace place;
    if (mapping.relative) {
        const float side = std::max(mapping.side_distance, 1.0f);
        place.pan = sfx_engine_pan(dx / side);
    } else {
        place.pan = sfx_engine_pan(stage_pan(stage, x, mapping.pan_to_camera));
    }
    place.gain = sfx_distance_gain(std::sqrt(dx * dx + dy * dy), mapping);
    return place;
}

void SfxPositions::tick(bool on, const A11yMatchState& match, const A11ySfxSources& sources,
    const SfxMapping& mapping) {
    /* A name or a hint the last tick left unused belongs to no start. */
    m_named.reset();
    m_hint = -1;
    let_go_of_ended();
    if (!on || !match.running) {
        forget();
        return;
    }
    m_placing = true;
    for (int slot = 0; slot < A11Y_MATCH_SLOTS; slot++) {
        for (int index = 0; index < 2; index++) {
            const A11ySfxFighter& f = sources.fighters[slot][index];
            std::optional<SfxPlace>& place = m_places[slot][index];
            if (!f.present) {
                place.reset();
            } else if (match.you.out) {
                /* Knocked out or waiting to respawn, your position is where
                 * you left the stage or sleep: no you to place from, so
                 * across the stage at the sound's own volume. */
                place = SfxPlace{
                    sfx_engine_pan(stage_pan(match.stage, f.x, mapping.pan_to_camera)), 1.0f};
            } else if (slot == match.you.slot && index == 0 && mapping.relative) {
                /* Your own sounds, from you: centred at their own volume. */
                place = SfxPlace{};
            } else {
                place = sfx_place(match.stage, match.you.x, match.you.y, f.x, f.y, mapping);
                if (slot == match.you.slot && index == 0) {
                    place->gain = 1.0f;
                }
            }
        }
    }
    /* Follow each voice to its fighter, its pan and its volume each set
     * only once it has moved: a still fighter's sounds need no call. A
     * voice that ends between the check above and its call is found ended
     * by the setter, and let go too. */
    std::erase_if(m_voices, [&](Followed& v) {
        const std::optional<SfxPlace>& place = m_places[v.source.slot][v.source.index];
        if (!place.has_value()) {
            return false;
        }
        if (std::abs(place->pan - v.pan) >= kRepanStep) {
            v.pan = place->pan;
            m_engine.remember(v.voice, v.pan);
            if (!m_engine.set_pan(v.voice, v.pan)) {
                return true;
            }
        }
        /* From the voice's own volume, the game's latest, so a fade the
         * game made is kept as the fighter comes and goes. */
        v.gain = place->gain;
        const std::uint8_t volume = scaled(v.own, v.gain);
        if (std::abs(volume - v.volume) < kRevolumeStep) {
            return false;
        }
        v.volume = volume;
        m_setting_volume = true;
        const bool live = m_engine.set_volume(v.voice, volume);
        m_setting_volume = false;
        return !live;
    });
}

int SfxPositions::game_volume(int voice, int volume) {
    /* The tick's own set, already scaled, with m_voices mid-pass. */
    if (m_setting_volume) {
        return volume;
    }
    for (Followed& v : m_voices) {
        if (v.voice == voice) {
            v.own = static_cast<std::uint8_t>(std::clamp(volume, 0, 255));
            v.volume = scaled(v.own, v.gain);
            return v.volume;
        }
    }
    return volume;
}

void SfxPositions::skip_start() {
    m_named.reset();
    m_hint = -1;
}

void SfxPositions::started(int voice, int track, std::uint8_t* volume, std::uint8_t* pan) {
    /* Whose: its own track, else the track a hit asked for, else the fighter
     * named just before it. Each is good for this start alone. */
    std::optional<SfxSource> source = sfx_track_source(track);
    if (!source.has_value() && m_hint >= 0) {
        source = sfx_track_source(m_hint);
        track = m_hint;
    }
    if (!source.has_value() && m_named.has_value()) {
        source = m_named;
        track = 0;
    }
    m_hint = -1;
    m_named.reset();
    if (!m_placing || !source.has_value()) {
        return;
    }
    const std::optional<SfxPlace> at = place(*source);
    if (!at.has_value()) {
        return;
    }
    const std::uint8_t own = *volume;
    *volume = scaled(own, at->gain);
    /* The pan the first layer takes. Each later layer takes the script's
     * own pan, which the engine moves by the remembered place as it starts
     * the layer (sfx_script_pan.hpp), so every layer of the sound starts
     * where its fighter is then. */
    *pan = at->pan;
    m_engine.remember(voice, at->pan);
    log_placed(track, *source, *volume, *at);
    follow(Followed{voice, *source, at->pan, own, at->gain, *volume});
}

void SfxPositions::follow(const Followed& followed) {
    /* Full, with more voices started since the tick than the engine holds:
     * those that ended since go first, and only then the oldest, a
     * backstop a live voice should never reach. */
    if (m_voices.size() >= kMostFollowed) {
        let_go_of_ended();
    }
    if (m_voices.size() >= kMostFollowed) {
        m_voices.erase(m_voices.begin());
    }
    m_voices.push_back(followed);
}

void SfxPositions::let_go_of_ended() {
    /* A voice that has ended no longer holds its id in its engine slot, so
     * the engine's check finds it without a setter call: a voice whose
     * fighter never moves would otherwise wait for the cap. */
    std::erase_if(m_voices, [&](const Followed& v) { return !m_engine.live(v.voice); });
}

void SfxPositions::forget() {
    m_placing = false;
    /* A voice still playing takes its script's pans as the game made them
     * again. */
    for (const Followed& v : m_voices) {
        m_engine.remember(v.voice, 0x80);
    }
    for (auto& row : m_places) {
        for (auto& place : row) {
            place.reset();
        }
    }
    m_voices.clear();
    m_named.reset();
    m_hint = -1;
}

std::optional<SfxPlace> SfxPositions::place(SfxSource source) const {
    if (!m_placing || source.slot < 0 || source.slot >= A11Y_MATCH_SLOTS || source.index < 0 ||
        source.index > 1)
    {
        return std::nullopt;
    }
    return m_places[source.slot][source.index];
}

}  // namespace a11y
