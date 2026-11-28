# 03 The pause screen in single-player modes

Status: ready-for-agent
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
