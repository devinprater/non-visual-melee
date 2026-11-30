# 06 Let go of voices that have ended

Status: ready-for-agent
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be).

## Problem

Both modules keep a list of the engine's voices, capped at the engine's pool size (0x60): `SfxPositions` the followed fighter voices, `StageSounds` every stage voice. A voice is let go only when a setter call reports it ended, and when the list is full the oldest is dropped, on the guess that it has ended.

- `StageSounds::tick` with Stage sounds on calls no setter, so nothing leaves the list but by that drop. After enough stage sounds, a loop that started with the match (Pokémon Stadium's crowd, Mute City's cars) is dropped while still playing, and switching Stage sounds off mid-match no longer mutes it.
- `SfxPositions` likewise keeps a voice whose fighter never moved until the drop, so on a busy stage a long sound can stop following its fighter.

## What to do

Add a read-only check of whether an engine voice is still live: its id still held by its slot (`v->unk == vid`) and its state flags set (`SMSTATE_MASK`), as `HSD_AudioSFXSetPan` checks before it sets anything. `HSD_AudioSFXCheck` will not do: during a netplay session it tells the simulation every voice has finished. The voice table `AXDriver_804C45A0` is file-static in `axdriver.c`, so this needs an accessor there: one line, marked `a11y`, that only reads, as CLAUDE.md's isolation rule allows. Reach it through `game_access.c`.

Each tick, both modules let go of every voice the check finds ended, before doing anything else with the list. The cap and the drop of the oldest stay as a backstop that a live voice should never reach.

## Done when

- `test_sfx_position.cpp` and `test_stage_sounds.cpp` cover a voice the fake engine reports ended being let go without a setter call, and a long-lived voice surviving many shorter ones past the cap.
- `docs/a11y/cues.md`, "Following and letting go" and "Holding it silent", say how ended voices are let go.
- The `verify` skill's quick level for positional sound effects passes (`run_level.py match_sfx match_stage_sounds`).
