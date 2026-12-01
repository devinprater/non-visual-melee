# Base port alternatives: initial investigation

A snapshot from late November 2026. The base port, melee-pc, had gone quiet, and Melee Unlocked was suggested as a possible new base. This file records what a first look found, so the question can be picked up again if it becomes relevant. It does not answer every question; the open ones are listed at the end. Later work supersedes it, and the numbers in it are as of the dates given.

## Decision

Stay on melee-pc for now, and keep Melee Unlocked as an option.

- melee-pc's silence is five weeks old, not a declared end, and the fork's releases still pair online with its v0.4.2.
- Moving would be close to a new port of the fork's base-facing parts, not a base swap (see "What moving would take").
- Melee Unlocked is young and mostly one developer's work; whether it lasts is unknown.

## When to revisit

- melee-pc stays silent for months, or is declared abandoned or archived.
- A bug players meet needs a base port fix that only the fork can make, and such fixes pile up.
- Melee Unlocked shows it lasts: more contributors, a steadier pace, a Mac build.
- Melee Unlocked's developers show interest in taking an accessibility hook interface into their code.
- A new base appears that both ports' communities move to.

## melee-pc's status

As of 2026-12-01:

- **Last commit and release:** 2026-10-21, v0.4.2. Nothing has been pushed to any branch since.
- **Before that, a very fast pace:** eight releases between 2026-09-22 and 2026-10-21, some days two.
- **No reply from the maintainer since 2026-10-22** on issues or pull requests. About 20 contributor pull requests wait without review, most of them bug fixes, and new crash reports arrive weekly unanswered. The fork's own report of a Stamina Mode crash on 64-bit builds (melee-pc issue #169) has no reply either.
- **Not archived,** and no notice of stepping back in the repository or the issues. The project's Discord was quiet too.
- **The maintainer was active elsewhere on GitHub** through November, so the project looks paused, not formally abandoned.

What it means while the pause lasts:

- Base merges have nothing to bring in, and fork releases keep pairing online with v0.4.2.
- Fixes players need come from the fork. Fixes unrelated to accessibility are already welcome on `dev` in their own commits, and the waiting contributor pull requests could be taken one by one. The cost is merge conflicts if the base port resumes and lands the same fixes in another form.

## Melee Unlocked

<https://github.com/hero88go/melee-unlocked>. A native Windows and Linux build of Melee with Slippi online play and an unlocked frame rate.

### What it is

It has two engines, picked in its launcher:

- **The source port, its main build:** the game compiled from the decomp, like melee-pc, but on a runtime of its own: a Direct3D 12 or 11 renderer, its own audio mixer on SDL2, its own controller input and its own netcode. It is not built on melee-pc's code.
- **A static recompilation:** the original disc's PowerPC code translated to C++ ahead of time and run on the same runtime. There is no decomp source behind it, so the fork's hooks could not reach it; the fork would work on the source port alone.

Its launcher is a native Windows program (standard controls, with custom-drawn backgrounds); its in-game settings menu (F1) is built with Dear ImGui, which gives a screen reader nothing to read on its own. ImGui can still be made to speak by hooking where each widget is built, a known approach, if less neat than walking RmlUi's document.

### Activity and licence

As of 2026-11-25:

- **Very active:** about 1,500 commits since September 2026, rising each month (790 in November), several releases a day at times.
- **Mostly one developer:** all but about 50 commits are by its author, written with heavy AI help. One outside contributor was opening pull requests in late November. This is the same pattern melee-pc had before it stopped.
- **GPL-3.0-or-later,** like the fork, with an added permission for NVIDIA, Intel and AMD upscaling libraries.
- **No Mac build yet;** Mac work sat in open pull requests.

### How it handles the decomp

The two ports keep their changes to the decomp in different ways, and the difference matters for the fork's hooks.

- **melee-pc** copies the decomp into its own tree (`src/melee/`) and edits the files in place. A fork hook there is a one-line edit to an ordinary file, and a base merge resolves it like any other edit.
- **Melee Unlocked** keeps the decomp as an untouched git submodule pinned to one commit (`sourceport/extern/melee`) and stores all its changes as one patch file, `sourceport/patches/melee-native.patch`: about 229,000 lines over about 840 files. A build runs `tools/prepare_native_sources.py`, which checks the pinned commit out and applies the patch. The developer edits a prepared checkout as normal source, then regenerates the whole patch with `git diff` and commits it; `.gitattributes` marks the patch `-diff`, so its changes show as binary in logs.

What that means:

- **Hooks in the game's code are hard to carry.** Editing their patch file means editing a diff of a diff. Regenerating it with the fork's hooks in it makes every file both sides change conflict on its `index` line at each merge. A workable route is a git repository of the decomp of the fork's own (the pinned commit, their patch as one commit, the fork's hooks as commits on top), with the build's patch generated from it. The clean route is their taking the hooks into their own patch.
- **Hooks in their own code are ordinary edits.** Much of their added behaviour, the online menus among it, lives in normal files (`sourceport/game`, `port/runtime`).
- **Their decomp has never moved.** It has been pinned to a 2026-09-09 decomp commit since the submodule was added. By late November the decomp was 207 commits and about 1,770 files ahead of it, and about 560 of the patch's files had changed upstream. Staying put may be deliberate: Slippi play needs the game to behave exactly like the console, and most newer decomp commits are renames that fix nothing.

### Online play

Melee Unlocked has three online systems:

1. **Slippi online:** Unranked, Direct codes and Teams against ordinary Slippi Dolphin players, with a Slippi account from the Slippi Launcher. This is the main reason it is interesting: blind players could play the existing Melee online community, not only users of one port.
2. **YouGame:** a third-party platform with its own accounts, matchmaking, ranked play, friends and doubles.
3. **Its own peer-to-peer system:** an opt-in lobby in its launcher, found through the public BitTorrent DHT, whose accepted matches start through Slippi Direct; and P2P Direct and P2P Unranked on its own protocol (`docs/mu-net-protocol.md`), between Melee Unlocked copies only, with no relay.

How Slippi works, in short: Slippi Dolphin is a modified Dolphin emulator running the real game with Slippi's code patched into it, which adds rollback netcode, replays (`.slp` files) and the online menus. Slippi's servers handle accounts and matchmaking; the match itself runs peer to peer. For a PC build to play against Slippi Dolphin, its simulation must produce exactly the frames the emulated console game does.

Melee Unlocked cannot play melee-pc builds, so the fork's current players would all have to move with it.

### Testing tools

- **Input scripts** in `port/scripts/`: button presses at fixed frame numbers counted from boot, with sections that loop through a match.
- **`tools/online_pair.py`:** two local copies play a full Slippi online match over direct local peering, no servers needed, and the log must show no desync. `--real` sends both through Slippi's real matchmaking with two accounts; `tools/online_quad.py` does four players.
- **`tools/validate_native.py`:** checks the simulation matches across its rendering modes. Unit tests run through ctest.

Compared with the fork's drivers: the scripts press at set frames rather than waiting for log lines, there is no speech log, and nothing reaches the launcher or the F1 menu the way the fork's event pipe does. The fork would need its own driver built on these, before most other porting work could be checked.

## What moving would take

As of 2026-12-01 the fork's footprint is 52 hook functions in `src/pc/a11y/a11y_hooks.h`, called from 67 places: 28 in 17 decomp files (menus, character and stage select, scenes, the memory card, unlock notices, the online menus, and the sound engine for positional sound effects) and 39 in the port layer (29 of them in the launcher).

### Carries over almost as is

Every port built on the decomp shares the same game code underneath, so the fork's knowledge of it carries over:

- reading game state through the decomp's headers (`game_access.c`), needing a review, not a rewrite, in case Melee Unlocked's patch changes a layout
- string tables, what each native screen shows, and the announcement logic
- speech through Prism, the voices, the settings model and the cue logic

### Re-placed

- the hook calls, mostly a mechanical job since the game's functions have the same names, but with the decomp patch problem above for the 28 in the decomp layer

### Rewritten for the new port

- readers for the launcher (native Windows controls) and the F1 menu (ImGui), replacing the RmlUi reader
- the cue engine's output, from SDL3 to SDL2 or Melee Unlocked's own mixer
- positional sound effects and Stage sounds, which change the game's own sounds inside its sound engine; Melee Unlocked has its own native audio core
- speech for the online screens: Slippi's menus, searches and connect codes, YouGame, and Melee Unlocked's lobby, in place of LAN and Direct Connect (the Direct Connect reader is a model)
- the drive tools; the connection checker would not apply

### The online rules, mapped

Each of the fork's online rules has a counterpart in Melee Unlocked:

- **Silent on re-run frames.** `mu_online_resim_active()` is true while a rolled-back frame re-runs, the counterpart of `pc_net_resim()`. A second rollback path, `mu_console_rollback_active()`, would need gating too.
- **Steering added at the pad, before netplay samples it (ADR-0004).** Melee Unlocked's own automatic L-cancel helper (`port/runtime/host/lcancel.cpp`) does exactly this: it raises the L trigger on the local pad as it is read, before the Slippi code sends it, so the press travels like a real one. Its comment makes the same argument as ADR-0004. Steering would go at the same place, the freshly polled pads in `hle_pad.cpp`.
- **Cues away from the game's sounds.** `mu_online_audio.c` keeps rollback-safe bookkeeping of the game's sound starts and their instance ids, its version of the problem `net_sfx_private` solves. Cues on the fork's own engine never reach it; positional sound effects, which change the game's sounds, would need checking against it.
- **Floor tests between frames only (ADR-0006).** Needs checking that Melee Unlocked's rollback snapshots never capture the moment between the raycast's marks and their clearing.

The difference is the peer: against Slippi Dolphin the other machine runs the emulated console game, so any change to the simulation becomes a desync against a real Slippi player. Slippi's pads carry a checksum of confirmed frames, so a desync would at least show in testing.

## Could the fork be a mod?

Not a drop-in one, today. Melee mods are Gecko codes (patches in the game's memory, which cannot reach a screen reader or play their own audio) or replaced disc files. Melee Unlocked's code-changing mods, Training Mode CE and 20XX TE, were rewritten as native code inside its own source by its developer (`sourceport/game/tmce`); it loads outside libraries only for graphics features.

The fork needs from its host: notice of each transition the hooks mark, reading game state, adding input, an audio stream of its own, rows in the settings menu, a re-run flag, and a way to read the port's own screens. No port offers that as a mod interface.

The fork is shaped like a mod all the same: `a11y_hooks.h` is a mod interface written from the mod's side, and all fork code lives behind it. A port that adopted such an interface, or a cross-port mod standard if one appears, would let the fork run as a mod. That is the same thing as a port taking the hooks into its code, so the useful question to a port's developers is whether they would.

## Console parity

Two different kinds of match matter for online play:

1. **PC copy against PC copy.** melee-pc copies agree across platforms: it builds the game with floating-point contraction off and its own trig functions, and its netcode notes (`docs/netcode-plan.md` in the base port) record Android ARM devices measured against x86-64 Linux with the arithmetic agreeing bit for bit. The fork's Direct Connect was play-tested against a Mac build over the internet.
2. **PC copy against the original game.** This is what playing against Slippi needs. melee-pc v0.4.2 does not match the console exactly: replays of tournament recordings through it diverge. The console fuses some multiply-adds into one rounded step; a PC build has to do the same in exactly those places, and match the console's trig and matrix rounding too.

Community work on the second was under way in November 2026, on melee-pc and in the decomp, with most of a set of tournament recordings reproduced exactly. If it lands in the decomp and a future melee-pc-based port, Slippi-compatible online play could come without leaving the fork's current base.

## The decomp project

doldecomp/melee, the source both ports build on:

| Month | Commits |
|---|---|
| 2026-06 | 195 |
| 2026-07 | 194 |
| 2026-08 | 256 |
| 2026-09 | 287 |
| 2026-10 | 71 |
| 2026-11 | 2 |

October's work was mostly readability: named constants, renamed symbols, tidied asserts. It has had lulls before (late 2025) and picked up again. Decomp updates matter less to a port once the game runs, since newer commits mostly give things names rather than fix behaviour.

## Risks

- **One developer, either way.** melee-pc stopped after a burst of work by one maintainer; Melee Unlocked has the same shape.
- **Slippi sets the pace.** Slippi expects players to stay current for online play. If Slippi changes and Melee Unlocked's developer is not there to follow, its Slippi play breaks.
- **Several releases a day** would make keeping up with Melee Unlocked far more work than melee-pc's base merges.
- **Assistive input in ranked play.** Melee Unlocked turns its own L-cancel helper to display-only feedback in YouGame's ranked brackets; steering would likely need the same, and Slippi's Ranked is a question for its team.
- **Mac players.** The fork has Mac builds; Melee Unlocked had none yet.

## Open questions

- Would Melee Unlocked's developers take a hook interface like `a11y_hooks.h` into their code, the decomp patch included?
- Will its F1 menu stay on ImGui?
- What is its Mac timeline?
- What is Slippi's position on assistive input like steering, in Unranked and in Ranked?
- Does Melee Unlocked's patch change any structure layout `game_access.c` reads?
- Can a driver like `drive.py`, with a speech log and the event pipe, be built on Melee Unlocked's input scripts?
- Do positional sound effects fit Melee Unlocked's audio core and its rollback sound bookkeeping?
- Does a better base emerge: a melee-pc successor with console parity, or wider platform support?

## Refreshing the picture

The figures above came from the GitHub API and local clones. To see where things stand again:

- melee-pc: `git fetch upstream`, then `git log -1 upstream/master`; its open issues and pull requests on GitHub, and whether the maintainer has commented recently.
- Melee Unlocked: clone it and read `README.md`, `docs/build-source-port.md` and `docs/mu-net-protocol.md`; `git log` for the pace, and whether the submodule pin in `sourceport/extern/melee` has moved.
- The decomp: commits per month on doldecomp/melee, and how far each port's pin is behind its `master`.
