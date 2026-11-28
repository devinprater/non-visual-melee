# 01 High scores on character select

Status: resolved (2026-11-28)
Type: task

Spec: `.scratch/home-run-contest/spec.md`. Read it first, then `docs/a11y/native-menus.md` (character select) and `src/pc/a11y/css_speech.cpp`.

## Machinery

- **The accessor** in `game_access.c`: a character's high score (`gm_801631CC(selkind)`) and the total (`gm_801631F0()`), truncated to one decimal as `mnCharSel_8025C020` does (`toFeet` / `toMeters`). The unit comes from the saved language, metres only for Japanese (`lbLang_IsSavedLanguageJP`), as the screen decides it.
- **The speech** in `css_speech.cpp`, from the existing `pc_a11y_css_frame` hook. In the Home-Run Contest (CSS match type `STADIUM_HOMERUN`), the portrait line adds "High score 10.4 Ft.". The opening adds the high score of the character the coin is on, if any, and "Total high score …".
- **Shaped for the panel.** Build it as the reading of the record panel, with the mode deciding which rows it holds, so that issue 05 adds Target Test and Multi-Man as rows, not as a second mechanism.

## Done when

- The spec's "High scores on character select" is said, and its unit tests pass.
- A drive script on `drive.py --card` logs:
  - the opening with "Total high score 0.0 Ft.";
  - a portrait line with "High score 0.0 Ft.";
  - after one attempt that scored, the return's opening with the new high score.
  The script joins the `verify` skill's menus level.
- `cmake --build build` passes with the "Rollback sections" line, as do the unit tests and `python tools/check_style.py`.
- `docs/a11y/native-menus.md` describes the high score panel (spec, "Docs").

## Comments

### 2026-11-28, implementation (agent)

Implemented in `src/pc/a11y/css_speech.cpp` from the existing `pc_a11y_css_frame` hook, with the snapshot in `game_access.c` and the shared distance words in the new `src/pc/a11y/distance_words.hpp`. No new hook and no footprint.

- **The panel's shape, for 05.** `A11yCssState` gains `records`, an `A11yCssRecordPanel` (`game_access.h`): the panel's kind (`A11Y_CSS_HOME_RUN_PANEL`, which names the rows), the character row for each of the 25 portraits (the panel's value with the coin there, looked up through the portrait's `ft_hudindex` as `mnCharSel_8025C020` does) and the total row, each an `A11yCssRecord` with a value kind (`A11Y_CSS_DISTANCE_RECORD`, centimetres and unit). `css_records` in `game_access.c` fills it by the match type, mirroring the panel's switch; `css_speech.cpp` labels the rows by the panel kind (`record_labels`) and words a value by its kind (`record_value`). Target Test and Multi-Man add a panel kind with its labels, a value kind or two (a count, a time) with their words, and their case in `css_records`.
- **Distance words, for 02.** `distance_words.hpp`: `tenths_from_centimetres(cm, unit)` truncates as `toFeet` and `toMeters` do, in single precision; `tenths_number(tenths)` prints "10.4"; `distance_words(tenths, unit)` adds the label, "10.4 Ft." or "3.2 m". The unit is a parameter (`A11yDistanceUnit`, `game_access.h`), so each snapshot answers its own screen's question: character select fills it from `lbLang_IsSavedLanguageJP`, and 02's meter snapshot fills it from `lbLang_IsSavedLanguageUS`. The meter keeps its own tenths (`fn_80180C60`), so 02 needs only `tenths_number` and `distance_words`.
- **Where it is said.** A portrait spoken anywhere (the coin entering it, the pickup's "Holding your coin. Fox. High score 0.0 Ft.", a step to it, a glide ending on another one) adds its character's row as its own sentence, through `spoken_words`; a step from coin to coin on one portrait still says the coin alone. The opening adds the chosen character's row and then the total, before Steering needs controller 1. `target_words` stays the target's name alone, so the glides' log lines still say `glide to "Fox"`.
- **Found: Ready to fight cut the opening off.** Back from an attempt the coin is still on Fox, and the Ready to fight banner shows just after the screen's first frame, so its interrupting announcement cut off the opening, high scores and all (the investigation's transcript shows the two about 10 ms apart). The same happens on any return to character select with the characters still chosen, VS included (`results_teams.drive`'s return now logs it queued). Ready to fight said alone while the opening is still the last thing said is now queued behind it (`m_opening_last`). In CHANGELOG.md under Fixed.
- **The total is truncated from the sum**, as the screen does, so it can read a tenth more than the rows added up (a unit test pins 10.4 and 100.0 against a total of 110.5).
- **Tests.** In `test_css_speech.cpp`, on the new `home_run_screen()` of `test_css_screen.hpp`: the truncation and the words in both units; the opening without a character (the total alone), with one, in metres, and with Steering's note after the panel; the portraits as the coin jumps in and enters them, a step to one, a step to a resting coin, a failed glide ending on another portrait; Classic's portraits without a row; the glide log's words; and Ready to fight just after the opening queued. `ready_to_fight_appears_and_disappears` now says a step first, since a banner straight after the arrival is the queued case.
- **Drive script.** `tools/a11y/css_home_run.drive`, on `drive.py --card` (`run_level.py` passes `--card=`), in the menus set: the Create Game Data prompt, the main menu tree to Stadium's Home-Run Contest, the opening with "Total high score 0.0 Ft.", "Holding your coin. Fox. High score 0.0 Ft.", one attempt on the earlier investigation's inputs, and the return's opening with Fox's new high score and the same total, then "Ready to fight. Press Start." queued. The investigation scored 10.4 Ft.; every run today, Accessibility off or muted, scored 22.3 Ft. with the same script, so the script pins only a distance other than 0.0 and the total equal to it.
- **Verification.** Menus level: the build with the "Rollback sections" line, `python tools/check_style.py`, unit tests (43 of 44, `launcher_data` the known failure), and `run_level.py menus`, 41 of 41 passed on the first run.
- **Left open.** The play test (04): the wording, and whether "Ft." reads well by ear. The metres path is checked by unit test only; no run had a Japanese saved language.

