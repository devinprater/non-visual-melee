# 03 Sounds placed from where you were knocked out

Status: ready-for-agent
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be).

## Problem

`SfxPositions::tick` (`src/pc/a11y/sfx_position.cpp`) places every fighter's sounds from `match.you.x/y` and never looks at `match.you.out`. While you are out (knocked out, or between death and respawn, `A11yMatchFighter.out`), that position is where you went off the stage or where you sleep, so every other fighter's sound comes hard from one side at the far level. In a stock match with three or four players, after your last stock this lasts the rest of the match, while you are listening to the others play on.

The position cues already avoid this: they go silent while you are out and relative to you is on (`OpponentPosition::tick` in `position_cue.cpp`, `item_position.cpp`).

## What to do

While you are out, place every fighter's sounds across the stage, as with Sound effects relative to you off (`stage_pan` with the position cues' camera switch), at full volume (gain 1), whatever Sound effects relative to you says, since there is no "you" to measure distance from. Back in play, on the respawn platform included, placing from you resumes on the next tick, and followed voices move with it as usual.

This was the review's recommendation. The alternatives were leaving the sounds as the game made them (centred) while you are out, or keeping your last position from while you were in play.

## Done when

- `test_sfx_position.cpp` covers it: with `you.out`, an opponent's place uses the stage pan with gain 1, relative on and off; with `you.out` cleared, placing from you returns.
- `docs/a11y/cues.md`, "Positional sound effects", says what happens while you are out, and `ACCESSIBILITY.md`'s "Positional sound effects" section says it in a sentence.
- The `verify` skill's quick level for positional sound effects passes (`run_level.py match_sfx match_stage_sounds`).
- No changelog line: the feature is still under Unreleased.
