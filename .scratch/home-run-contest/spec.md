# Home-Run Contest: speech

Status: agreed 2026-11-28 (design conversation with the maintainer)

The maintainer agreed:

- The scope: the Home-Run Contest end to end, with the pause screen of every single-player mode.
- The high scores on character select: where they are said and in what words.
- Distance announcements while Sandbag flies, and the contest result.
- What the pause screen says, and that unpausing and Retry say nothing.
- No change to the cues now; the play test checks two doubts about them.

The wording is a first proposal for the play test to judge, and so is the distance announcements' pace.

## Goal

A blind player picks a character for the Home-Run Contest knowing that character's high score and the total, hears Sandbag's distance climb as it flies, then the contest result. Pausing tells them what the pause screen offers, Retry included, which a sighted player reads off the screen.

Vocabulary is `CONTEXT.md`: distance, distance meter, contest result, distance announcement, high score, total high score, pause screen, plus announcement, coin, portrait and scene. How the game's menus run is in `docs/a11y/native-menus.md`; what the game knows in a match is in `docs/a11y/gameplay-state.md`.

## What already works

The maintainer has heard all of this in the contest:

- The item's position cue follows the Home-Run Bat.
- The opponent's position cue follows Sandbag.
- Sandbag's damage is said in the opponents' voice, with Opponents' damage set as the player chooses.
- The main menu tree names Stadium and Home-Run Contest with the game's description ("Smash Sandbag as far as you can!").
- Character select says its opening ("Home-Run Contest character select. Player 1, Fox."), the portraits, the coin and "Ready to fight. Press Start."
- Unlock notices and challengers after the contest have their own readers.

The time left is never said: its marks are whole minutes and 30 seconds, and the contest's limit is 10 seconds. The game's announcer counts down from 5 to 1 itself, which is enough (below, "Not said").

## Scope

In:

- **Home-Run Contest character select** (CSS match type `STADIUM_HOMERUN`, 0x10): the high score and the total high score.
- **The contest's match** (`GM_HOME_RUN_CONTEST`, 0x20): distance announcements and the contest result.
- **The pause screen in every single-player mode**: Classic, Adventure, All-Star, Target Test, the six Multi-Man modes, Event Match and the Home-Run Contest. Its hints come from each mode's rules, so one reader serves them all.

Out, each with an issue of its own:

- **Target Test's and Multi-Man Melee's records on character select** (issue 05). The same game function draws them in the same panel, so the reading built here should take them as one small addition each. Their own end screens are part of that issue's look.
- **The pause screen in VS matches and online** (issue 06): any human can pause there, so who paused matters; online, a predicted pause can be undone.

Out, with no issue:

- **Training**: its pause is the Training menu, which has its own reader.
- **The camera's pause controls**: the stick turns the camera, which tells a blind player nothing.

## What the game gives us

These facts come from reading `src/melee/gm/gmhomerun.c`, `gm_180A.c`, `gmvs.c`, `gmpause.c`, `src/melee/gr/grhomerun.c` and `src/melee/mn/mncharsel.c`, and from driven runs on 2026-11-28.

### Flow

- **The mode's two states.** `gm_Mode_Homerun_States` holds `GS_CSS`, then `GS_VS`. There is no stage select and no results scene.
- **After the match**, `gm_801B9DD8` saves the high score, runs the unlock checks, and goes back to character select. A pending unlock or challenger goes to its own scene first.
- **Retry.** `OUTCOME_RETRY` goes straight to a new attempt, skipping character select.
- **Who plays.** Player slot 1 is Sandbag (`Ft_Kind_Sandbag`, a CPU on team 1). The Home-Run Bat is placed at stage init, so it is already there at GO.

### The match

- **Rules** (`gm_801B9A3C`): a 10-second countdown and no random items.
- **No end graphic.** There is no GO, no TIME! and no GAME!. The match ends only once the contest result is final.
- **The distance** is how far Sandbag is past the platform's end: `grHomeRun_8021EA30` each tick, stored in centimetres (`Ground_801C57F0`). It never goes below 0.
- **The distance meter** (`fn_80180C60`, models `IfHrReco` and `IfHrNoCn`):
  - It shows the running best in tenths: tenths of a foot on a US saved language, otherwise tenths of a metre, capped at 9999.9.
  - It plays a tick sound each time the distance passes another unit.
  - It is visible from the start, reading "0.0 Ft.".
- **The contest state** (`lbl_80472E48`, `gm_180A.c`):
  - Sandbag has landed, or time is up: the end proc starts watching the distance.
  - Final: after landing, once the distance has held for 60 ticks. After time-up without a landing, once it has held for 120 ticks, which is always "No Distance".
  - Final with a distance of 0 is "No Distance" too.
  - After a final result, the match ends 240 ticks later, or when P1 presses A after 60 ticks.
- **New record.** Once final and not "No Distance", the game compares the distance with the character's high score:
  - If it is greater, it shows the "NEW RECORD" tag and plays its sound once (`lbl_804D65D4`).
  - Equalling the high score shows no tag (seen in a run).
- **Time-up** (`fn_80180C60`): it hides the timer and turns off P1's input (`Player_80031790(0)`).

### High scores

- **Where they are kept**: `FighterData.x7C.x84` in centimetres, one per character.
- **The readers**: `gm_801631CC(selkind)` for one character, `gm_801631F0()` for the capped total.
- **Where they are shown**: only on Home-Run Contest character select (`mnCharSel_8025C020`, case `STADIUM_HOMERUN`), in a panel at the bottom right. Neither the Stadium menu nor the Data menus show them.
  - **HIGH SCORE** is the high score of the character under P1's hand or coin (`doors[0].sel_icon`), blank when on no character.
  - **TOTAL HIGH SCORE** is the sum over all characters.
- **Format**: `"%.1f"` after truncation (`toFeet`: cm / 30.4788; `toMeters`: cm / 100), with the unit label "Ft." or "m".

### Units

- **There is no setting.** The unit follows the saved language.
- **Each screen asks its own question:**
  - The meter uses feet when the saved language is US (`lbLang_IsSavedLanguageUS`).
  - Character select and the field's signs use metres when it is Japanese (`lbLang_IsSavedLanguageJP`).
- **Each screen is read in its own unit.** The two questions differ only for a language that is neither, and on this port a PAL disc reads as US.

### The pause screen

- **Who can pause** (`gm_DoPauseChecksAndRoutine`, `gmvs.c`): in single-player modes, only the controller of player slot 0, once the HUD is up. Some boss stages turn pausing off.
- **What it does:** it dims the music, plays the pause sound and hides the damage panels and the timer. The distance meter stays.
- **What it draws** (`gm_801A0FEC`, `gmpause.c`), all as pictures:
  - "P1 Pause";
  - the stick icon (rule `x3_1`);
  - the hint "Z RETRY" (rule `x3_3`);
  - the hint "L+R+A+ST RESET" (rule `x3_5`).
  - Rule `x3_6` draws no pause screen at all (Training).
- **The keys:**
  - Z retries (rule `x3_2`).
  - L+R+A+Start leaves (rule `x3_4`).
  - Start unpauses.
  - All three are the pauser's, and only after 10 frames.
- **Which modes offer Retry:**
  - Yes: the Home-Run Contest, Target Test, every Multi-Man mode and Event Match.
  - No: Classic, Adventure and All-Star show the reset hint alone.
- **Today the fork says nothing** on pause, unpause or Retry. The cues stop on pause and start again on unpause, because `A11yMatchState.paused` reads the whole pause word.

## Decisions

### High scores on character select

- **Each portrait the coin enters**, in the Home-Run Contest only, adds the high score of that portrait's character to the portrait line, in the game's words: "Fox. High score 10.4 Ft.". A character who has never played says "High score 0.0 Ft.".
- **The opening** adds the high score, when the coin is on a character, and the total high score: "Home-Run Contest character select. Player 1, Fox. High score 10.4 Ft. Total high score 10.4 Ft.". With the coin on no character the screen's high score is blank, so it is left out and only the total is said.
- **The total high score** is said in the opening alone, since it is the same for every portrait.
- **The return after an attempt** plays the full opening again, with the updated high scores, as a scene change does now.
- **The words.**
  - The fork's labels: "High score" and "Total high score", the screen's "HIGH SCORE" and "TOTAL HIGH SCORE" in sentence case.
  - The value: computed as the screen computes it, truncated to one decimal, with the screen's unit label ("Ft." or "m").
  - "Ft." is kept unless the play test finds it reads badly.
- **The reading is built for the panel, not for the mode**, so Target Test's and Multi-Man's records (issue 05) can join it as one addition each.

### Distance announcements

- **When they run:**
  - They start once the meter leaves 0, meaning Sandbag is past the platform's end.
  - They stop while the game is paused, and end at the contest result.
  - A pause during the flight resumes them on unpause.
- **Pace.** They are spoken by time: every so often, if the meter has moved since the last one. The pace is a tuning value, set by ear in the play test.
- **The words:** the meter's number as shown, without the unit, which never changes and comes with the result ("45.2"). This is a small reword from the screen's form, to fit the pace. If the play test finds the lines still run too long, whole units ("45") are the next step.
- **On the screen reader**, each line interrupting the one before.
- **A switch, as a tuning value**, on by default, beside the pace in the match announcements' tuning. It can be promoted to a setting later if a player asks; the maintainer keeps the Accessibility category uncluttered for now.

### The contest result

- **When:** once the result is final, which is when the big panel comes up. It interrupts the last distance announcement.
- **Where:** on the screen reader.
- **The words**, in the screen's form:
  - a distance: "10.4 Ft.";
  - a beaten high score: "10.4 Ft. New record.", even though the game plays its own sound for it;
  - Sandbag never left the platform: "No Distance."
- **Nothing else:** not the previous high score, and not that A skips ahead.
- **Said once per attempt.** A retry starts afresh (`pc_a11y_scene_entered`).

### The pause screen

- **When:** as the pause takes hold, in every single-player mode where the game draws its pause screen.
- **The words:** "Paused." then the hints the mode's rules show, in the game's words with the keys spelt out:
  - with Retry: "Paused. Z, retry. L+R+A+Start, reset.";
  - in Classic: "Paused. L+R+A+Start, reset.".
- **Left out:**
  - the stick icon: the camera tells a blind player nothing;
  - "P1": in these modes only controller 1 can pause.
- **On the screen reader**, interrupting.
- **Silent:**
  - unpausing, because the cues starting again cover it;
  - Retry, because the game's "Ready" sound and the cues starting again cover it;
  - L+R+A+Start, because the next scene's opening covers it.

### Not said

- **The time left**: the game's announcer counts down from 5 to 1.
- **The 10-second limit at the start**: it is always 10 seconds.

### The cues

No change. The play test checks two doubts, each filed as an issue if heard:

- **Time-up.** The game turns P1's input off at time-up, which may silence both position cues while Sandbag is still flying.
- **Position cues follow the camera.** HRC stretches the stage's right camera bound far out (`grHomeRun_8021C754`). With the switch on, that may squeeze the platform into the left part of the pan.

### Hosting

- **Read only**, as everywhere in a match.
- **The usual speech gate**: `game_hook_may_speak()` for hooks, and silence while `pc_net_resim()` is true. Every mode here is offline, but the gates stay.
- **High scores**: read by an accessor in `game_access.c` through `gm_801631CC` and `gm_801631F0`. The unit comes from the saved language, as the screen's does. The words go to the existing character select speech, from its existing frame hook.
- **Distance and the result**: a snapshot in `game_access.c` of the meter's value as it draws it, and of the contest state: final, "No Distance", new record. It is read from `pc_a11y_match_tick` while the game mode is `GM_HOME_RUN_CONTEST`.
  - **New record** is the game's own decision, read where the game makes it (the new-record joint shown, or the once flag `lbl_804D65D4`), not a comparison of the fork's own. The high score is raised at match exit, so a comparison could race it.
  - The file-static state may need an accessor in `gm_180A.c`. If so, it is a one-line footprint, marked `a11y`.
- **The pause screen**: a hook, `pc_a11y_match_paused(...)`, at the transition in `gm_DoPauseChecksAndRoutine`, once the pause flag is set. It carries the pauser and the hint bits as drawn (`var_r4`), and fork code decides what to say.
  - Implementation confirms that a single-player mode's pause, and no other, gets speech. The hook fires in VS too, and stays silent there until issue 06.
  - No unpause hook: nothing is said there. The distance announcements already see the pause through the match state.
- **The fork's words** ("High score", "Total high score", "New record", "No Distance", "Paused", "Z, retry", "L+R+A+Start, reset") live in the readers or a small names file, as the other readers keep theirs.

## Tests

- **Unit tests:**
  - Character select: the high score on each portrait line in the Home-Run Contest only, the opening with and without a character, "0.0".
  - A new suite for the contest:
    - distance announcements start at the first non-zero value, follow the pace, skip an unchanged value, stop while paused and end at the result;
    - each of the three results;
    - a retry starting afresh;
    - the switch off.
  - A new suite for the pause screen: each combination of hints, a VS pause silent.
- **Drive scripts** (each issue):
  - character select with the high scores;
  - an attempt with a hit to a deterministic distance: an earlier investigation's inputs scored 10.4 Ft. twice, "NEW RECORD" on the first and none on the second;
  - an attempt with "No Distance";
  - a pause with Retry, and a second pause left with L+R+A+Start.
  - All run on `drive.py --card` (a fresh card of the run's own), since high scores are saved.

## Docs

- `docs/a11y/gameplay-state.md`: a "The Home-Run Contest" section with the contest state, the distance and its units, and the new-record decision.
- `docs/a11y/native-menus.md`:
  - the high score panel on character select;
  - a "The pause screen" section with its rule bits, keys and the modes that offer Retry.
- `ACCESSIBILITY.md`: the Home-Run Contest and the pause screen. `CHANGELOG.md`: lines under `## Unreleased`.
- The `verify` skill: the new scripts and their expected lines.
- `CLAUDE.md`: an "Accessibility status" line for the Home-Run Contest and one for the pause screen, each naming the play test as waiting (issue 04).
