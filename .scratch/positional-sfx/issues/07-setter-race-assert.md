# 07 The engine's setters can assert on a voice ending under them

Status: resolved (2026-11-30)
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be). A base port bug that the contribution makes more frequent.

## Problem

`HSD_AudioSFXSetPan` and `HSD_AudioSFXSetVolumeEx` (`src/sysdolphin/baselib/axdriver.c`) check that the voice still holds its id and is active before taking the engine's lock (`OSDisableInterrupts`), then act under the lock. For a voice with no synth voice yet (`vID == -1`) they assert that it is still active. The audio thread runs the engine under that same lock (`render_frame` in `src/pc/audio.c`), so it can end the voice between the check and the lock, for example a voice whose synth play failed, or whose script keyed it off first. The assert then fires, and `__assert` does not return: the game stops.

The base port's own calls have the same race. Positional sound effects add calls as fighters move, and Stage sounds adds a volume call for every muted stage voice on every tick, so it comes up more often.

## What to do

In each setter of `axdriver.c` with this pattern (the two above, and any other that checks `v->unk` and the flags before the lock), check the id and the flags again inside the lock and return false when the voice is no longer the one asked for, in place of asserting. The fork's callers already treat false as "ended".

It helps every player, so by CLAUDE.md's isolation rule it is not footprint: an unmarked fix in a commit of its own, listed among the fork's commits to base port files. It is not sent upstream unless the maintainer asks for that.

## Done when

- The setters recheck inside the lock, and the fix is its own commit.
- The build, the unit tests and the `verify` skill's quick level for positional sound effects pass, and its online level too, since the setters take netplay handles.

## Comments

### 2026-11-30, implementation (agent)

Fixed in `src/sysdolphin/baselib/axdriver.c`, commit da2e636a, unmarked and on its own, under `#ifdef TARGET_PC` as the base port's other changes to decomp files are, so the original code stays as found around it.

- **The setters.** Six had the pattern: `HSD_AudioSFXSetPan`, `HSD_AudioSFXSetVolumeEx`, `HSD_AudioSFXSetPitchFid`, `HSD_AudioSFXSetMix`, and the stream channels' `PStreamPauseCh` and `PStreamResumeCh`. Each now checks again, right after taking the lock, through one helper, `AXDriverVoiceHeld(v, vid)` (the id still in its slot and the state flags set), and answers false, restoring the lock, for a voice no longer the one asked for. The comment above the helper says why. `HSD_AudioSFXKeyOff` already took the lock before its check. The asserts stay, now unreachable by this race: a voice still held with no synth voice is active, since the engine sets the sleep state only after a synth play.
- **More than the assert.** A voice that ended through the synth's kill callback keeps its `vID`, so before the fix a setter that lost the race changed a dead synth voice, which may already play another sound; `SetPitchFid` and `SetMix` could change the slot's next sound outright. The recheck closes those too.
- **Not a setter:** `HSD_AudioSFXCheck_ask` reads `v->vID` without the lock; it only asks, and during a session the simulation is told every voice has finished anyway. Left as it is.
- **Test.** No unit test: the engine is a decomp file no test links, and the race needs the audio thread. Instead a temporary build (not committed) ended the voice on purpose in the window between the first check and the lock, on every tenth call. Without the recheck `match_stage_sounds.drive` stopped at once with `PANIC axdriver.c ... assertion "(v->flags&SMSTATE_MASK) == SMSTATE_ACTIVE" failed` in `HSD_AudioSFXSetVolumeEx`, exit 0xC0000409, which confirms the issue's reading; with it, both forced endings were answered false and the script passed. A busy spin in the window without forcing caught nothing in the drive runs: they make only a few hundred setter calls, so the race is rare there, as expected.
- **Docs.** `docs/a11y/cues.md`, "Following and letting go", no longer says each call races the audio thread; the comment above `a11y_game_sfx_set_pan` in `game_access.c` says the check is under the lock. A line in CHANGELOG.md under Fixed, since a player could meet the crash. The `verify` skill is unchanged: no tool, script, log line or known failure changed.
- **Verification.** The build with the "Rollback sections" line, `python tools/check_style.py`, unit tests (47 of 48, `launcher_data` the known failure), a bounded `vs` run with four CPUs (the fight scene entered, clean exit), quick level for positional sound effects with `MELEE_A11Y_CUES=1` (`run_level.py match_sfx match_stage_sounds`, 2 of 2), and the online level (`run_level.py online`): 8 of 10, `match_net` and `match_items_net` among the passes; `direct_back` and `direct_lost` failed at their `clipboard -$` wait, and again on a rerun of `direct_back`, because the maintainer's clipboard holds text the hub reads as a code (`clipboard #CONTAINS`), the known cause the `verify` skill names. Both sessions met and returned to the hub.
- **For 05.** Its hook in `HSD_AudioSFXSetVolumeEx` fits after the recheck block, where the voice is known to be the one asked for and the lock is held, before `voice_id = v->vID;`.
- **For 06.** Its read-only accessor can reuse `AXDriverVoiceHeld` on `&AXDriver_804C45A0[vid & 0x7F]` after the same range check the setters make (`vid >= 0`, index below 0x60), still one line.
