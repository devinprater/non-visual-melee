# 01 High scores on character select

Status: ready-for-agent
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
