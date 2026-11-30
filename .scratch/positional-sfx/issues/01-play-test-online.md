# 01 Play test positional sound effects online by ear

Status: ready-for-human
Type: task
Blocked by: none

Positional sound effects were play-tested by ear offline, in Training with Reverb off (`tools/a11y/listen_sfx.drive`) and in a live match. Online, the drive runs show both copies placing sounds with no desync, but nobody has listened.

The maintainer plays an online match with NVDA, against a friend or a second instance, fork build against fork build and against a base port build, and listens for:

- The opponent's sounds coming from their side and quieter far away, as offline.
- No centred copy of a sound, no sound snapping between places, and nothing placed that is not a fighter's, around rollbacks especially. A fighter's sound on no track of its own (most of them) that a rollback starts late plays centred, as the game made it, a known gap: note how often that is heard.

Findings become new issues here.

## Comments

### 2026-11-30, review of the follow-ups 03 to 07 (agent)

Left for the maintainer's judgement from the review of c823e913..HEAD (issues 03 to 07):

- **Is the status line's "play-tested by ear" still true?** CLAUDE.md's Positional sound effects line says the feature was play-tested by ear offline. Since then a long sound's volume follows its fighter (05), sounds are placed across the stage while you are out (03) and a later layer or pan step starts where the fighter is (04, a guard: the disc has no later layers). `listen_sfx.drive` gained steps for the first and the moving sound; nobody has heard them. Options: hear them in this play test (or the listen run, offline), or name them in the status line as waiting on this issue. Recommendation: listen in the listen run, then say which.
- **Switching Positional sound effects off mid-sound.** `SfxPositions::forget` (`sfx_position.cpp`) lets go of every followed voice and leaves each where it was: a long sound already playing stays at its scaled volume and placed pan until it ends (a sound object recovers on the game's next set; a plain voice does not). Recorded as open in 05. Options: in `forget`, set each still-live voice back to its own volume and the centre; or leave it, since it needs the switch flipped during a long sound. Recommendation: leave it unless it is heard.
- **The two voice lists repeat one shape.** `SfxPositions` and `StageSounds` each have an `Engine` with `set_volume` and `live`, the cap at the engine's pool, "full: let go of ended, then drop the oldest", and `let_go_of_ended`; `cue_system.cpp` builds the same lambdas twice. A shared capped voice list would hold it once. Recommendation: leave it while there are two users.
