# 03 The pause screen in single-player modes

Status: resolved (2026-11-28)
Type: task

Spec: `.scratch/home-run-contest/spec.md`, "The pause screen". Read it first, then `src/pc/a11y/training_speech.cpp` (the Training menu, Training's own pause, which this leaves alone).

## Machinery

- **The hook**: `pc_a11y_match_paused(...)`, one line in `gm_DoPauseChecksAndRoutine` (`src/melee/gm/gmvs.c`), placed after the pause flag is set. It is declared in `a11y_hooks.h` and gated in `hooks.cpp` by `game_hook_may_speak()` and `pc_net_resim()`. It passes the pauser and the hint bits as the pause screen draws them.
- **The reader** (new, for example `pause_speech.cpp`):
  - In a single-player mode with a pause screen drawn, it says "Paused." with the hints shown: "Z, retry." for rule `x3_3`, and "L+R+A+Start, reset." for `x3_5`.
  - It is silent in VS (issue 06), in Training (no pause screen), and on unpause, Retry and leaving.
- **The modes**: the single-player list in the spec's "Scope", decided as the game decides it (`gm_IsCurrently1PMode_inline`) or by an equivalent check in fork code.

## Done when

- The pause screen is said as the spec has it, and its unit tests pass.
- A drive script on `drive.py --card` in the Home-Run Contest logs:
  - "Paused. Z, retry. L+R+A+Start, reset.";
  - nothing on Z, then the new attempt's cues starting;
  - "Paused." again on a second pause, and nothing on unpause;
  - a third pause left with L+R+A+Start, back to character select's opening.
  The investigation's script (pause, Z, pause, unpause, pause, L+R+A+Start) is a fair model.
- A VS pause in a run logs no pause speech.
- If a quick run reaches one, a Classic pause logs "Paused. L+R+A+Start, reset.".
- `cmake --build build` passes with the "Rollback sections" line, as do the unit tests and `python tools/check_style.py`.
- `docs/a11y/native-menus.md` has "The pause screen" (spec, "Docs"). `ACCESSIBILITY.md`, `CHANGELOG.md` and a `CLAUDE.md` status line are updated, the status line naming issue 04 as the waiting play test.

## Comments

### 2026-11-28, implementation (agent)

Implemented in the new `src/pc/a11y/pause_speech.cpp` (`PauseSpeech`), from the new hook `pc_a11y_match_paused(pauser, hints)`: one call in `gm_DoPauseChecksAndRoutine` (`gmvs.c`) right after `gm_SetDbPauseFlag`, plus the header's include there, declared in `a11y_hooks.h` and gated in `hooks.cpp` by `game_hook_may_speak()`.

- **The hint bits.** The hook hands over `var_r4` as `gm_801A0FEC` takes it (1 reset, 2 Retry, 4 the stick), or 0 under `x3_6`, where the game draws nothing. With 0 `gm_801A0FEC` hides the whole overlay, "P1 Pause" too, so 0 is "no pause screen" either way and needs no value of its own; the reader says nothing for it.
- **The modes: confirmed that a single-player mode's pause, and no other, gets speech.** The reader asks the game's own `gm_IsCurrently1PMode_inline` through the new accessor `a11y_game_single_player_mode` (`game_access.c`), the same check the game uses to let only player slot 0 pause. Its list is the spec's plus Training, which hands over no hints and so stays silent. The hook fires in VS too (the debug VS match of `results_no_contest.drive` ends from a pause), silent there; `GM_ONLINE` is not on the list either. A challenger's fight (`GM_CHALLENGER_APPROACH`) is player slot 0's pause in the game but not on the single-player list, so it stays silent: issue 06's to decide.
- **The words**, on the screen reader, interrupting: `"Paused. Z, retry. L+R+A+Start, reset."`, `"Paused. L+R+A+Start, reset."` in Classic, Retry first since the screen draws "Z RETRY" left of the reset hint (seen in a screenshot); the stick and "P1" left out. A stick-only screen, which no mode has, would say `"Paused."`.
- **Silences**: nothing hooks the unpause, Retry or leaving. The cues log their stops on the pause tick and their starts on the unpause and on the retry's first tick, which the run shows; the distance announcements were already silent on the pause word.
- **Tests**: `test_pause_speech.cpp` (new suite `pause_speech`): both hints, the reset hint alone, the other combinations, every VS combination silent, and no pause screen silent.
- **Drive scripts**: `tools/a11y/home_run_pause.drive` (new, in the menus set, on `drive.py --card=`): a pause with both hints, Z with nothing said up to the new attempt's `cue your position start` (an `absent` step), a second pause, Start with nothing said up to the cues starting again, and a third pause left with L+R+A+Start to character select's opening; `run_level.py` counts exactly three `"Paused.` lines. `css_classic.drive` now ends with a pause in Classic's first match, `"Paused. L+R+A+Start, reset."`. `results_no_contest.drive`'s VS pause is checked silent by `run_level.py` (`"Paused` added to its absent lines).
- **Verification**: the build with the "Rollback sections" line; `python tools/check_style.py`; unit tests 45 of 46, `launcher_data` the known failure; `run_level.py menus`, 43 of 44 on the first run, `css_training` (its glide to the CPU's coin ended as the coin was picked up) passing on an unchanged rerun.
- **For issue 06**: the hook already carries the pauser's controller port; VS draws the reset hint alone. Online, if a pause reaches the hook, it comes inside the simulated tick: the gate silences re-runs, but a mispredicted pause, once said, is not taken back. The VS-like modes that only player slot 0 may pause (the challenger's fight, VS scene 0x81 in `gm_DefaultVSGetPauser`) are worth a look there.
- **Left open.** The play test (04): the words by ear, and whether Retry and the unpause need nothing said. Adventure, All-Star, Target Test, Multi-Man and Event Match pauses were not driven; their hints come from the same bits.
