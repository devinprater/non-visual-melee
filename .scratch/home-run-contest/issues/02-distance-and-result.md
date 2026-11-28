# 02 Distance announcements and the contest result

Status: ready-for-agent
Type: task

Spec: `.scratch/home-run-contest/spec.md`. Read it first, then `docs/a11y/gameplay-state.md` and `src/pc/a11y/match_announcer.cpp` (the nearest reader polled from the match tick).

## Machinery

- **The snapshot** in `game_access.c`:
  - the meter's value as `fn_80180C60` draws it, in tenths of the meter's unit (feet when the saved language is US);
  - the contest state from `lbl_80472E48` (`gm_180A.c`): final, "No Distance", and the game's own new-record decision.
  - If the state is file-static, add an accessor in `gm_180A.c` as one line of footprint, marked `a11y`.
- **The reader** (new, for example `home_run_speech.cpp`), polled from `pc_a11y_match_tick` while the game mode is `GM_HOME_RUN_CONTEST` and started afresh by `pc_a11y_scene_entered`. It holds:
  - the last distance said and when it was said;
  - whether the result has been said.
- **Distance announcements**:
  - They start at the meter's first non-zero value and go on at the pace, skipping a value unchanged since the last one.
  - They are silent while the match is paused, and end at the result.
  - On the screen reader, interrupting.
- **The contest result**: once final, interrupting: "10.4 Ft.", "10.4 Ft. New record." or "No Distance.".
- **Tuning values**: the switch and the pace, beside the match announcements' tuning in `match_announcement_settings.cpp`. They are registered as tuning values, not shown as settings.

## Done when

- The spec's "Distance announcements" and "The contest result" are said, and their unit tests pass.
- Drive scripts on `drive.py --card` log:
  - an attempt with a hit:
    - distance announcements rising, then "10.4 Ft. New record." (or whatever distance the inputs give);
    - the same inputs again: the same distance with no "New record";
  - an attempt where Sandbag never leaves the platform: "No Distance." and no distance announcement.
  The scripts join the `verify` skill's menus level, or a level the skill finds better.
- With the switch off in the run's `a11y.ini`, the result is still said, and no distance announcement is.
- `cmake --build build` passes with the "Rollback sections" line, as do the unit tests and `python tools/check_style.py`.
- `docs/a11y/gameplay-state.md` has "The Home-Run Contest" (spec, "Docs"). `ACCESSIBILITY.md`, `CHANGELOG.md` and `CLAUDE.md`'s status line are updated, the status line naming issue 04 as the waiting play test.
