# 03 Sounds placed from where you were knocked out

Status: resolved (2026-11-30)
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

## Comments

### 2026-11-30, implementation (agent)

- **The change.** `SfxPositions::tick` (`sfx_position.cpp`) checks `match.you.out` before anything else for each present fighter: while you are out, every place, your own fighter's and Nana's included, is `sfx_engine_pan(stage_pan(stage, x, pan_to_camera))` at gain 1, whatever Sound effects relative to you says. The first tick you are back in play (the respawn platform counts, as `A11yMatchFighter.out` says) places from you again. Nothing else changed: the places flow as before into the starts, the followed voices' pan and volume, the script pan table and, between ticks, the volume hook through `Followed::gain`, so a long sound playing as you are knocked out moves to its fighter's place on the stage and rises to its own volume at the next tick, and goes back to its place from you, scaled, the tick you return.
- **Tests.** `test_sfx_position.cpp`'s `test_while_you_are_out`: with you out past the left blast zone, an opponent's start takes the stage pan with gain 1 (`place()` too), for relative on and off and either frame (camera or blast zones), and your own start the stage pan of where you are at its own volume. Then a followed voice, started from you at half volume: knocked out, the next tick pans it to the stage's place and sets it to its own volume, and the game's own volume on it passes as it is; back on the respawn platform, the next tick pans it from you again and scales the game's latest volume by the distance, and the game's volume after that is scaled again. Red before the change at the first assertion.
- **In the game.** No drive script makes a sound reach the engine while you are out: in `match_stocks.drive` (Link walks off the left edge against a still Mario), nothing of either fighter's started between the knockout and the respawn, and Link's own sound on the knockout's tick was placed from the tick before, centred, as before. So the change is checked by the unit test alone; a run where an opponent plays on after your last stock is the maintainer's to hear (01's play test, or any stock match with three or four players).
- **Docs.** `docs/a11y/cues.md`, a new "While you are out" under "Positional sound effects", with the reason and the alternatives weighed; `ACCESSIBILITY.md`'s "Positional sound effects" says it in a sentence. No CHANGELOG line: the feature is still under Unreleased. The `verify` skill is unchanged: no tool, script, log line or known failure changed.
- **Verification.** The build with the "Rollback sections" line, `python tools/check_style.py`, unit tests (47 of 48, `launcher_data` the known failure), a bounded `vs` run with four CPUs and one stock each (the fight scene entered, clean exit; the debug match has no local player, so it places nothing), `match_stocks.drive` muted with the cues (passed), and the quick level for positional sound effects (`MELEE_A11Y_CUES=1 run_level.py match_sfx match_stage_sounds`, 2 of 2).
