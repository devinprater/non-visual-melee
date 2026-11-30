# 07 The engine's setters can assert on a voice ending under them

Status: ready-for-agent
Type: task
Blocked by: none

Found in the review of the positional sound effects contribution (commits 274cb6ff and c9d180be). A base port bug that the contribution makes more frequent.

## Problem

`HSD_AudioSFXSetPan` and `HSD_AudioSFXSetVolumeEx` (`src/sysdolphin/baselib/axdriver.c`) check that the voice still holds its id and is active before taking the engine's lock (`OSDisableInterrupts`), then act under the lock. For a voice with no synth voice yet (`vID == -1`) they assert that it is still active. The audio thread runs the engine under that same lock (`render_frame` in `src/pc/audio.c`), so it can end the voice between the check and the lock, for example a voice whose synth play failed, or whose script keyed it off first. The assert then fires, and `__assert` does not return: the game stops.

The base port's own calls have the same race. Positional sound effects add calls as fighters move, and Stage sounds adds a volume call for every muted stage voice on every tick, so it comes up more often.

## What to do

In each setter of `axdriver.c` with this pattern (the two above, and any other that checks `v->unk` and the flags before the lock), check the id and the flags again inside the lock and return false when the voice is no longer the one asked for, in place of asserting. The fork's callers already treat false as "ended".

It helps every player, so by CLAUDE.md's isolation rule it is not footprint: an unmarked fix in a commit of its own, listed among the fork's commits to base port files. It is not sent upstream unless the maintainer asks for that.

## Done when

- The setters recheck inside the lock, and the fix is its own commit.
- The build, the unit tests and the `verify` skill's quick level for positional sound effects pass, and its online level too, since the setters take netplay handles.
