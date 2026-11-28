/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Distances as the Home-Run Contest's screens show them, in tenths of a foot
 * or of a metre with the unit's label: "10.4 Ft.", "3.2 m"
 * (.scratch/home-run-contest/spec.md, "High scores" and "Units"). Which unit
 * a screen shows is the snapshot's to say (A11yDistanceUnit). The words and
 * the labels are here, for every reader that says a distance, and so is
 * character select's truncation from centimetres; the distance meter keeps
 * tenths of its own, which its snapshot (a11y_game_home_run) works out as the
 * meter does. */
#pragma once
#include "game_access.h"
#include <cstdint>
#include <string>
#include <string_view>

namespace a11y {

/* The unit's label as the screens draw it after the number. */
inline std::string_view distance_unit_label(A11yDistanceUnit unit) {
    return unit == A11Y_METRES ? "m" : "Ft.";
}

/* A distance saved in centimetres, in tenths of the unit, truncated as
 * character select's panel does it (toFeet and toMeters in mncharsel.c), in
 * single precision as there: 320 cm is 104 tenths of a foot. */
inline int tenths_from_centimetres(std::uint32_t centimetres, A11yDistanceUnit unit) {
    float per_unit = unit == A11Y_METRES ? 100.0f : 30.4788f;
    return static_cast<int>(10.0f * (static_cast<float>(centimetres) / per_unit));
}

/* Tenths as the screens print them, one decimal: "10.4", "0.0". The game
 * prints a float with "%.1f" (the panel) or draws the digits of its tenths
 * (the meter); for the distances a contest reaches, both are these digits. */
inline std::string tenths_number(int tenths) {
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

/* "10.4 Ft." */
inline std::string distance_words(int tenths, A11yDistanceUnit unit) {
    return tenths_number(tenths) + " " + std::string(distance_unit_label(unit));
}

}  // namespace a11y
