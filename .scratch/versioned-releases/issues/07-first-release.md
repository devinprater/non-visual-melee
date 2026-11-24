# 07 The first release, 0.1.0

Status: resolved (2026-11-24)
Type: task
Blocked by: 05, 06

Spec: `.scratch/versioned-releases/spec.md`. The maintainer runs `/release` with a minor bump, from `0.0.0` to `0.1.0`, and checks the result by ear.

## What to try

- **Before the release**, download `ci-latest`'s Windows zip and keep it. It is labelled a dev build at `0.0.0`, and is used below to hear the update notice.
- **The draft's notes**, as the skill shows them: is the header's "Plays online with" line clear? Are the requirements right? Do the headings work in NVDA's heading navigation once published?
- **`readme.html` and `changelog.html`** from the release zip, opened in a browser: do they read well by heading, or does pandoc's page need its contents list or style changed (the spec's open question 1)?
- **The launcher** of the release zip: does it say the version as you want it heard ("0.1.0 (Melee-PC v0.4.2)"), and "Non-Visual Melee is up to date"?
- **The update notice**: open the launcher of the kept `0.0.0` zip, with the update check on. Does it say "Update available: 0.1.0", and does Open in browser reach the release page?
- **The link** in `ACCESSIBILITY.md` (`releases/latest`) reaches 0.1.0, not `ci-latest`.

## Done when

The release is published, and the maintainer's findings are recorded below, each fixed or filed as its own issue.

## Comments

### Review of issues 01 to 06 (2026-11-23), left for the maintainer

- **A refused check speaks GitHub's own message** (`src/pc/a11y/update_hooks.cpp`, `update_check.cpp`'s `pick_release`). On Windows the base port's WinHTTP fetch ignores the HTTP status, so GitHub's rate limit (60 unauthenticated requests an hour per address) reaches the fork's parser, which now reports it as a failed check, where the base port said "up to date". The status line, the reader and `melee-pc.log` then carry the whole message: "Could not check for updates: API rate limit exceeded for <the player's IP address>. (But here's the good news: Authenticated requests get a higher rate limit. ...)". Options: keep it; cut it at its first sentence (still the address); or a fixed phrase of the fork's for any refusal, such as "Could not check for updates: GitHub refused the check, try again later." Recommended: the fixed phrase, which keeps the address out of logs players send back.
- **The update banner says the version three times**: "Update available: 0.1.1", the title "Non-Visual Melee 0.1.1 beta", then "A newer version of Non-Visual Melee is available (0.1.1). Download ...". The screen shows all three; the fork owns the description's words (`update_check.cpp`'s `description`), so it could drop its version. Recommended: judge it by ear with the kept `0.0.0` zip above, then decide.

### The release (2026-11-24)

Non-Visual Melee 0.1.0 beta was published with `/release` from `dev` at `e19530c6`, tagged `a11y-v0.1.0`, playing online with Melee-PC v0.4.2. The tag build passed, `releases/latest` reaches 0.1.0, and the notes' download link finds the zip.

The maintainer's findings:

- **The notes and the documents** work by ear: headings, links and the rest of the release page, `readme.html` and `changelog.html`.
- **The update notice**: a saved `ci-latest` build said 0.1.0 is available, and the launcher's buttons led to the 0.1.0 release.
- **The draft's notes** were edited on GitHub before publishing to add the demo video; the line is now in `tools/a11y/release_notes.py` for every release, with 0.1.0 named and linked as the release it was made for.
- **The review notes above**: a refused check names no address since `42c06744`. The update banner's version said three times was heard with the update notice, and no change was asked.

Filed from the release: the release skill's gaps, fixed in `.claude/skills/release/SKILL.md`, and the CI actions' Node.js 20 deprecation, issue 08.
