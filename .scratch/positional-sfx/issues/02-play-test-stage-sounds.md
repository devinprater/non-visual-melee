# 02 Play test Stage sounds by ear

Status: ready-for-human
Type: task
Blocked by: none

The Stage sounds switch is checked by `tools/a11y/match_stage_sounds.drive` through the log alone.

The maintainer plays on a stage with sounds of its own (Corneria, Mute City, Pokémon Stadium) with NVDA and listens for:

- Stage sounds off: the stage's own sounds gone, fighters, items and the announcer untouched.
- Switched off from the port menu mid-match: a stage sound already playing goes quiet too.
- Switched on again: the stage's sounds back, and nothing stuck silent.

Findings become new issues here.
