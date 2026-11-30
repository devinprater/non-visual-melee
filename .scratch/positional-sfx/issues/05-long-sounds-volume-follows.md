# 05 A long sound's volume follows its fighter

Status: ready-for-agent
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be). Best done together with 04, which changes the same following.

## Problem

A sound started through the engine (`pc_a11y_sfx_started`) has its volume scaled once, by the gain at its start. `SfxPositions::tick` then follows it in pan only, so a long sound, such as a charge loop, Kirby's inhale, fire or a voice clip, keeps the loudness it started with while its fighter comes near or goes far. Sound objects (landings, steps) do get their volume scaled every frame by `pc_a11y_sound_object_volume`, so the two kinds of sound behave differently.

The primer (`docs/a11y/cues.md`, "Following and letting go") gives the reason it was left out: a later volume change is the game's own, a fade, and setting the volume from the fork would override it.

## What to do

Have a followed voice's volume follow its gain without losing the game's own volume changes. One way is for the fork to keep each followed voice's own volume (the game's, as it started and as the game later sets it) and set the engine's volume to that times the current gain whenever the gain moves enough, as the pan is set now. The game's own later changes go through `HSD_AudioSFXSetVolumeEx`, so it needs a hook there that scales the game's value by the voice's current gain, the same idea as the sound object volume hook. Check in the engine where later layers take their volume (`v->volume` in `AXDriverExec`) so that they are scaled alike.

Any new hook in a base port file is one line, declared in `a11y_hooks.h`; the maintainer agreed to them in the review.

## Done when

- `test_sfx_position.cpp` covers a followed voice's volume changing with its fighter's distance, and a game fade on that voice still being heard, scaled.
- `docs/a11y/cues.md`, "Following and letting go", says how volume now follows, and any new hook is in the CLAUDE.md status line's list of hooks.
- The `verify` skill's quick level for positional sound effects passes, and its online level too.
- The listen run (`tools/a11y/listen_sfx.drive`) gets a step with a long sound whose fighter comes near and goes far, for the maintainer to hear.
