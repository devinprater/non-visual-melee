# 01 Play test positional sound effects online by ear

Status: ready-for-human
Type: task
Blocked by: none

Positional sound effects were play-tested by ear offline, in Training with Reverb off (`tools/a11y/listen_sfx.drive`) and in a live match. Online, the drive runs show both copies placing sounds with no desync, but nobody has listened.

The maintainer plays an online match with NVDA, against a friend or a second instance, fork build against fork build and against a base port build, and listens for:

- The opponent's sounds coming from their side and quieter far away, as offline.
- No centred copy of a sound, no sound snapping between places, and nothing placed that is not a fighter's, around rollbacks especially. A fighter's sound on no track of its own (most of them) that a rollback starts late plays centred, as the game made it, a known gap: note how often that is heard.

Findings become new issues here.
