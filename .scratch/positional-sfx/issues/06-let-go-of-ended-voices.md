# 06 Let go of voices that have ended

Status: resolved (2026-11-30)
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

## Comments

### 2026-11-30, implementation (agent)

- **The test.** `HSD_a11y_AudioSFXLive(vid)` in `axdriver.c`, one line marked `a11y` inside 07's `#ifdef TARGET_PC` block, after `AXDriverVoiceHeld`, which it reuses behind the setters' range check. `game_access.c` declares it locally, as it does `gm_a11y_HomeRunState`, and wraps it as `a11y_game_sfx_live`. It reads without the engine's lock, as the setters' own first check does, which is safe one way round: the audio thread ends a voice by clearing its state in one store and never revives it, and only the game thread gives a slot a new id, so a voice read as ended has ended; one ending just after is found at the next tick or by a setter. Taking the lock was weighed and left out: on the game thread `OSRestoreInterrupts` delivers due alarms, and a call per voice per tick would add such points for no gain.
- **The modules.** `SfxPositions::Engine` and a new `StageSounds::Engine` each gain `live`. Both ticks first let go of every voice the test finds ended (`let_go_of_ended`), then do as before; a setter's false still lets go of one that ends in between. The cap stays as the backstop, and a start into a full list first lets go of those ended since the tick before dropping the oldest. `StageSounds` gains `tracked()` for the tests. `Followed` is unchanged, so 05 can add its volume state there.
- **Tests.** Both suites: a voice the fake engine reports ended let go at the next tick with no setter call (for `SfxPositions` with its fighter still and with it moving; for `StageSounds` with the switch on and off), a long-lived voice surviving three pools' worth of short ones and still followed or muted, and the cap still holding at 0x60 for live voices. Without the change the new assertions fail.
- **Checked against the real engine.** A temporary build (not committed) logged, in four-CPU `vs` runs on Mute City with Stage sounds off and on, how many stage voices the test let go and whether the setter ever accepted one it called ended: 64 and 67 let go, never a mismatch, the list holding 0 to 3 voices where it used to fill to the cap. A like run on Pokémon Stadium (90 seconds, switch off) muted only two sounds, at a transformation: its crowd never came through `pstadium.ssm` there, so whether Stage sounds mutes the crowd at all, as the primer's mental model says, is open for the maintainer's ear (02's play test).
- **Docs.** `docs/a11y/cues.md`, "Following and letting go" and "Holding it silent", rewritten; CLAUDE.md's Positional sound effects and Stage sounds lines name the accessor. No CHANGELOG line: both features are still under Unreleased. The `verify` skill is unchanged: no tool, script, log line or known failure changed.
- **Verification.** The build with the "Rollback sections" line, `python tools/check_style.py`, unit tests (47 of 48, `launcher_data` the known failure), bounded `vs` runs with four CPUs on Mute City (the fight scene entered, clean exit), the quick level for positional sound effects (`run_level.py match_sfx match_stage_sounds`, 2 of 2, before and after the diagnostic build), and, though the issue asks only quick, the online level's match scripts (`run_level.py match_net match_items_net`, 2 of 2), since the test runs during netplay.
