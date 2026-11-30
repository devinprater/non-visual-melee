# 02 Play test Stage sounds by ear

Status: resolved (2026-11-30)
Type: task
Blocked by: none

The Stage sounds switch is checked by `tools/a11y/match_stage_sounds.drive` through the log alone.

The maintainer plays on a stage with sounds of its own (Corneria, Mute City, Pokémon Stadium) with NVDA and listens for:

- Stage sounds off: the stage's own sounds gone, fighters, items and the announcer untouched.
- Switched off from the port menu mid-match: a stage sound already playing goes quiet too.
- Switched on again: the stage's sounds back, and nothing stuck silent.

Findings become new issues here.

## Comments

### 2026-11-30, review of the follow-ups 03 to 07 (agent)

- **A muted stage sound can be set audible between ticks.** Three reviewers found it; it predates the follow-ups. A stage that sets its own sounds' volume as it plays (`Ground_801C5630`, which Big Blue's cars and Kongo Jungle call) goes through `HSD_AudioSFXSetVolumeEx` like any game volume change, and a muted stage voice passes the volume hook as asked, so it plays at the stage's volume until the tick sets it back to 0, while the audio thread may render in between: possibly heard as blips. Unmuted, a voice also gets its start volume back, not the stage's latest. With the volume hook from 05 the fix is cheap: `CueSystem::sfx_volume` asks `StageSounds` too, which keeps the game's volume as the one to restore and answers 0 for a muted voice, with a flag letting its own tick sets through as `SfxPositions` does; the per-tick hold could then go. Not done in the review: it changes what the switch does and nobody has heard the gap. Listen for it on Big Blue with Stage sounds off; recommendation: make the change.

### 2026-11-30, play test (maintainer)

Played on Mute City with NVDA. Stage sounds off and on worked nicely, including switching it while a stage sound was playing. The suggestion in the review comment above (asking `StageSounds` in the volume hook, so a stage's own volume change cannot unmute a muted voice between ticks) stays undone: it is fixed later only if the gap becomes a notable problem by ear.
