# 06 The pause screen in VS matches and online

Status: needs-triage
Type: task
Blocked by: 03

Issue 03 reads the pause screen in single-player modes only. In VS matches:

- **Any human may pause.** "P2 Pause" matters there, so the pauser's player label probably belongs in the line.
- **The hints differ:** a VS match shows only the reset hint.
- **Online**, the "Pause" rule decides whether pausing is allowed; Ranked turns it off. A pause arrives as input and could be predicted, then undone on a re-run. The `pc_net_resim()` gate stops repeats, but not a mispredicted pause being spoken.
- **A challenger's fight** (`GM_CHALLENGER_APPROACH`) is offline and only player slot 0 may pause it, like VS scene 0x81 in `gm_DefaultVSGetPauser`, but it is not on the game's single-player list, so issue 03 leaves its pause silent.
- **To decide:** the wording with the pauser, whether unpausing says anything when another player unpauses, and how to speak an online pause safely.

Out of scope for `.scratch/home-run-contest/spec.md`, agreed 2026-11-28.
