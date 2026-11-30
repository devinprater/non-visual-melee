# 04 A moving sound's later layers start where the sound began

Status: ready-for-agent
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be). Best done together with 05, which changes the same following.

## Problem

A sound is a script that may start several layers (`AXDriverExec` in `src/sysdolphin/baselib/axdriver.c`, opcode 0x1). The first layer takes the voice's `pan`; every later one, and every loop of a looped sound, takes the script pan `x1C`. `pc_a11y_sfx_started` sets `x1C` to the place once, at the start.

As the fighter moves, `SfxPositions::tick` re-pans the voice through `HSD_AudioSFXSetPan`, which moves only the synth voice playing now and leaves `x1C` alone. So each later layer starts at the place the sound began, and the relative pan command (opcode 9) adds its step to that stale `x1C` too. Only the absolute pan command (opcode 8) asks the fork's table (`pc_a11y_sfx_script_pan`). A long sound with layers, such as a charge, a loop or a voice clip, snaps back to its starting side at each new layer, and stays there if the fighter has stopped moving by then (the tick re-pans only when the place moves).

## What to do

Make a later layer start from the voice's current place: the place `sfx_remember_pan` last stored, plus the script's own offset from the centre, as `sfx_script_pan` already does for the absolute pan command. The usual way is a one-line hook in `AXDriverExec` where a later layer takes `x1C`, declared in `a11y_hooks.h` and answered on the audio thread from the lock-free table in `sfx_script_pan.cpp`. A voice the fork never placed must sound exactly as before. The relative pan command has to keep working on top of the place, so `x1C` may need to hold the script's own pan with the place applied only at the layer start; decide that from the code.

This is a new hook line in a base port file (`axdriver.c`), which the maintainer agreed to in the review.

## Done when

- `test_sfx_position.cpp` covers the table's answer for a later layer after the place has moved, for a placed voice and for one that was never placed.
- `docs/a11y/cues.md`, "Every layer of a sound" and "Following and letting go", say how the following reaches later layers, and the hook is in the CLAUDE.md status line's list of hooks.
- The `verify` skill's quick level for positional sound effects passes, and its online level too, since the hook runs on the audio thread during netplay.
- A listen run (`tools/a11y/listen_sfx.drive`) gets a step with a long, moving sound, for the maintainer to hear; whether it works is the maintainer's to say by ear.
