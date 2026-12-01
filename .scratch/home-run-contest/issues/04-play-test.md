# 04 Play test by ear

Status: resolved (2026-12-01)
Type: task
Blocked by: 01, 02, 03

The maintainer plays the Home-Run Contest with NVDA and judges the wording and pace in `.scratch/home-run-contest/spec.md`.

## What to try

- **Character select.**
  - Move the coin across portraits: is "High score 10.4 Ft." clear after each name, and does "Ft." read well?
  - Listen to the opening's total high score.
  - Check the return after an attempt.
- **Distance announcements.**
  - Is the pace right for a short tap and for a long hit?
  - Do the tenths help or clutter? Whole units are the fallback.
  - Do they sit well with the meter's own tick sound?
  - The pace is `match_announcements.home_run_distance_pace` in `a11y.ini`, a tuning value, read live, so it can be set mid-session; `match_announcements.home_run_distance` switches them off.
  - Turning Match announcements off silences them too (02's choice, like Time left), while the result is still said: is that right?
  - A long hit to try: take the Home-Run Bat behind you and swing it at Sandbag (forward smash); it flew 368.7 Ft. in the drive runs.
- **The contest result.** Listen for "10.4 Ft.", "New record" against the game's own sound, and "No Distance."
- **The pause screen.**
  - Hear "Paused. Z, retry. L+R+A+Start, reset."
  - Check that Retry and unpausing need nothing said.
  - If convenient, check a pause in Classic or Target Test.
- **The cues.**
  - Time-up: let time run out with Sandbag still in the air. Do the position cues fall silent?
  - Walking the platform, does your position cue move across the middle? (The pan is framed around the platform here, whatever Position cues follow the camera says.)

## Done when

The findings are recorded below, each either fixed or filed as its own issue, and `CLAUDE.md`'s status lines say the Home-Run Contest and the pause screen were play-tested.

## Comments

### 2026-11-28, code review (agent)

The review of 01 to 03 left these for the maintainer; its fixes are in their own commit.

- **The pause line runs on after the pause.** "Paused. Z, retry. L+R+A+Start, reset." takes a few seconds, and nothing cuts it: no unpause hook, and the first distance announcement comes only once Sandbag passes the platform's end. A quick Start or Z leaves the hints reading over a 10-second attempt. Listen for it; if it grates, the match tick could stop speech on the first unpaused tick while the pause line is still the last thing said (`pause_speech.cpp`). Recommendation: decide by ear here.
- **Ready to fight can now go unsaid.** Since 01, "Ready to fight. Press Start." said alone right after character select's opening is queued behind it (`css_speech.cpp`, `m_opening_last`), in every mode, VS included. A D-pad step pressed while the opening still reads interrupts both, so the banner, still up, goes unsaid. Before 01 the banner cut the opening off instead. Listen on a return from an attempt with a quick step; if it matters, a step that interrupts a queued Ready to fight could add it to its own line. Recommendation: keep the queueing, decide the step case by ear.
- **CLAUDE.md, three wording points** (left alone: CLAUDE.md is the maintainer's to edit):
  - The pause screen's status line names the hook's call site ("the `pc_a11y_match_paused` hook in `gm_DoPauseChecksAndRoutine`"), which the rule opening "Accessibility status" leaves to the grep: "the `pc_a11y_match_paused` hook" would do.
  - The isolation rule's new sentence on accessors names its one instance and where it is declared ("so far `gm_a11y_HomeRunState` in `gm_180A.c`, declared in `game_access.c` beside its one use"), which the grep, the status line and `gameplay-state.md` already say; the general rule alone would do. The bullet now lists five kinds of footprint after "one-line hooks and nothing else"; sub-bullets, one per kind, would read better by heading and line.
  - The Home-Run Contest's status line, "the snapshots' record panel in `a11y_game_css_state` and `a11y_game_home_run`", reads as if both held the record panel: "the record panel in the snapshot `a11y_game_css_state`, the snapshot `a11y_game_home_run`".
- **"Record panel" against `CONTEXT.md`.** The code names character select's bottom-right panel the record panel (`A11yCssRecordPanel`, `css_records`), built for 05's Target Test and Multi-Man records too, while `CONTEXT.md`'s High score entry lists "Record" under Avoid. Options: a "Record panel" entry in `CONTEXT.md`, or another name in the code. Recommendation: the entry, since the panel holds more than high scores once 05 lands.
- **The record rows' shape, for 05.** `A11yCssRecord` (`game_access.h`) carries `unit` on each of its 26 rows, though one answer serves the screen, and a `centimetres` value that 05's counts and times will not fit. Recommendation: reshape it in 05, when its rows are known.

### 2026-11-28, CLAUDE.md wording applied (agent)

The maintainer approved the review's three CLAUDE.md points, now applied: the pause screen's status line names the hook alone; the isolation rule's footprint kinds are sub-bullets, the accessor's without its one instance; the Home-Run Contest's line names each snapshot apart.

### 2026-12-01, the cues' pan on the Home-Run stage (agent)

Heard in the play test: every cue placed on the stage, your position cue always, sounded from the left. The stage stretches its right camera side and right blast zone out to where Sandbag lands (about 41,000 units, the platform from -45 to 51), so either pan frame put the whole platform hard left. Fixed: on this stage `stage_pan` mirrors the camera box's left side about the stage's origin, whatever Position cues follow the camera says, so the platform's ends sound about halfway to each side and Sandbag in flight on the right (`docs/a11y/cues.md`, "Drivers"). Listen again: walking between the bat and Sandbag should move your position cue across the middle.

### 2026-12-01, the distance pace (agent)

Heard in the play test: the distance announcements came too often at the old default; 1.5 s between them suited the maintainer, set in their `a11y.ini`. That is now `match_announcements.home_run_distance_pace`'s default (`match_announcement_settings.cpp`, with `MatchAnnouncementValues`' own default to match).

### 2026-12-01, the bat's cue at time-up (agent)

Heard in the play test: when time ran out with the Home-Run Bat still lying on the platform, your and the opponent's position cues stopped but the item's position cue went on pulsing. The position cues stop because the game turns your input off; the item cues stop at GAME! or TIME!, which the contest never shows. Fixed: the match snapshot now counts the contest's own end of the attempt, time-up or Sandbag's landing (`b76`, added to `gm_a11y_HomeRunState`), as the match decided, so the item cues stop on the same tick as the others (`game_access.c`, `docs/a11y/cues.md`, "The match snapshot"). `home_run_no_distance.drive` now waits for the item cue's stop before "No Distance." Heard again by the maintainer: at time-up all the cues now fall silent together.

### 2026-12-01, play test done

The maintainer play-tested the Home-Run Contest by ear with NVDA. Character select works well. The distance announcements are fine at the new pace, and Match announcements off silencing them while the result is still said is right. The contest result and the pause screen are good, and the pause screen worked in Multi-Man Melee too. The cues work after the fixes in the comments above. The review's open points (the pause line running on, Ready to fight going unsaid, "Record panel" against `CONTEXT.md`, the record rows' shape) need no fixing before acceptance and stay as they stand; the last two are noted on 05, where the panel grows.
