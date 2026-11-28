# 02 Distance announcements and the contest result

Status: resolved (2026-11-28)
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

## Comments

### 2026-11-28, implementation (agent)

Implemented in the new `src/pc/a11y/home_run_speech.cpp` (`HomeRunSpeech`), fed from the `pc_a11y_match_tick` hook in every scene and reset by `pc_a11y_scene_entered`, with the snapshot `a11y_game_home_run` (`A11yHomeRun`) in `game_access.c`. No new hook.

- **Footprint: one accessor.** The contest state is file-static in `gm_180A.c`, so it holds one line of the fork's at its end, `gm_a11y_HomeRunState`, marked `a11y`, packing `b32` (final), `b10` ("No Distance", nonzero rather than 1: the match-end proc moves it to 2) and `lbl_804D65D4` (the new-record decision) into bits. It is declared in `game_access.c` beside its one use, not in `a11y_hooks.h`, since it is no hook. CLAUDE.md's isolation rule now names such accessors as footprint.
- **The meter's value** comes from `gm_80180AE4()`, public, the meter's tenths of a metre in centimetres, put through the meter's own casts and cap; the unit from `lbLang_IsSavedLanguageUS`, as the meter asks. `distance_words.hpp`'s `tenths_number` and `distance_words` word it.
- **"The match is on"** is the game mode and a fighter on the live list: the contest state keeps the last attempt's final result on character select, so the mode alone would say it again there.
- **The words and modes**: distance announcements `"22.3"` and the result `"22.3 Ft."`, `"22.3 Ft. New record."`, `"No Distance."`, all on the screen reader, interrupting. Metres would say `"3.2 m."` (unit test only).
- **Pace and switch**: `match_announcements.home_run_distance` and `match_announcements.home_run_distance_pace`, tuning values after the settle time in `match_announcement_settings.cpp`, read into `MatchAnnouncementValues`. The pace starts at 1 second, for the play test to set. The first value off 0 is said at once; after that at most one a pace, and a pace with the meter still says the next change at once. A decision of mine: the Match announcements master switch also silences the distance announcements, as it does Time left; the result is said whatever the switches say. The play test may want that otherwise.
- **The pause**: read from the pause word (`gm_801A4624`) in the snapshot, not a hook; nothing is said while it is set, and the announcements go on from the unpause. Issue 03's hook is left to 03.
- **A deterministic hit.** `css_home_run.drive`'s jabs and tilts score differently from attempt to attempt within one run too (23.6 then 22.3 Ft.), so they could not pin "the same distance, no New record". The Home-Run Bat does: Fox rolls back onto it (R+Left), takes it (A), rolls forward to Sandbag's left, which turns him about (R+Right), and swings it right (Right+A, a turnaround forward smash). Rolls cover a fixed distance and one bat hit on Sandbag at 0% flies the same each time: 368.7 Ft. in all seven attempts across five runs, while the sampled distance announcements in between vary with when each pace falls (121.7 or 123.6, 242.1 or 246.0, ...).
- **Drive scripts**, both on `drive.py --card` and in the menus set: `tools/a11y/home_run_result.drive` (two bat attempts: rising distance announcements, `"368.7 Ft. New record."`, the return's opening with that high score, then the same distance with no "New record") and `tools/a11y/home_run_no_distance.drive` (no input: `"No Distance."` after time-up, no distance announcement before it, high score still 0.0). The second needed a way to check that something was not said, so `drive.py` gained an `absent RE` step: it fails if a line from the last press through the line the last wait matched matches RE. Checked both ways: it passes on the no-distance run and fails on a bat attempt's first distance.
- **The switch off**, checked by hand (a tuning value has no row a script could set): `MELEE_A11Y_SETTINGS` naming a scratch file with `match_announcements.home_run_distance = off`, one bat attempt: `"368.7 Ft. New record."` alone, the `absent` step passing; the same script without the file fails it on `"0.9"`. The verify skill says how.
- **Tests**: `test_home_run_speech.cpp` (new suite `home_run_speech`): the start at the first value, the pace, an unchanged value skipped, silence while paused and the resumption, the three results, metres, the result ending the announcements, a retry, nothing outside the match, the switches and a live pace. `test_match_announcer.cpp`'s `the_rows` checks the two tuning values.
- **Verification**: the menus level with the match announcements' scripts (`run_level.py menus match_damage match_thresholds match_stocks match_time match_stock_steal`): 45 of 48 on the first run, `css_home_run` (stuck after the Create Game Data prompt), `launcher_update` and `launcher_up_to_date` (the canned check's answer before its wait) failing under the load of a bigger set, all three passing on an unchanged rerun; a bounded `vs` run; the build with the "Rollback sections" line; `python tools/check_style.py`; unit tests 45 of 45 (`launcher_data`, the known failure, passed this time).
- **Left open.** The play test (04): the pace and the words by ear, whether "Ft." reads well, whether the master switch should silence the distances, and the spec's two cue doubts (time-up silencing the position cues mid-flight; the position cues following the camera's stretched bound). Issue 03: the distance announcements already stop on the pause word, so its pause line will come on a tick when they are silent.

