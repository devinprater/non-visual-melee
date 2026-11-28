# 04 Play test by ear

Status: ready-for-human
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
  - With Position cues follow the camera on, does the platform's pan sound squeezed?

## Done when

The findings are recorded below, each either fixed or filed as its own issue, and `CLAUDE.md`'s status lines say the Home-Run Contest and the pause screen were play-tested.
