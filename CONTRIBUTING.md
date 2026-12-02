# Contributing to Non-Visual Melee

Contributions are welcome! Non-Visual Melee is a hobby project with one
maintainer, so this page is short: a few things that make a pull request easy
to review and merge.

## Before you start

- **Small fixes and improvements:** just open a pull request.
- **Bigger features**, or changes to how something existing works: please talk
  about it first, on the
  [Discord channel](https://discord.gg/muRgv2GYHe) or in a GitHub issue, so we
  agree on the idea before you put a lot of work into it.
- **Other platforms** are welcome too. Windows is the main platform; support for
  another one is community-maintained by whoever contributes it.

## How the project is set up

The project is developed with [Claude Code](https://claude.com/claude-code).
Its rules live in [CLAUDE.md](CLAUDE.md), which Claude Code reads on its own:
where fork code goes, how it hooks into the base port, what keeps online play
safe, and which docs and changelog lines a change updates. If you work without
Claude Code, please read it yourself, or if you work with another coding agent
make sure your agent reads it.

## Making the change

- **Start from the latest `dev`** and open the pull request against `dev`, not
  `master`. If `dev` moves while you work, merge it into your branch before
  opening the pull request, so any conflicts are solved on your side.
- **Verify it** with the `verify` skill (`.claude/skills/verify/SKILL.md`): the
  build, the style check, the unit tests and the drive scripts. The drive
  scripts run only on Windows; on another system, say what you could not run.
- **Run the code review skill** (`/code-review` in Claude Code,
  `.claude/skills/code-review/SKILL.md`) on your branch. It fixes what it
  thinks are obvious problems in a commit of its own and reports the rest. Use
  your own judgement on those remarks, and put the ones you are unsure about in
  the pull request's description.

## The pull request's description

Please include:

- **What it does**, and why.
- **How you verified it:** play testing by ear (with which screen reader),
  drive scripts, unit tests, an online session, and so on.
- **What was not verified**, and why. For example, online play with another
  person, which not everyone can set up. If the change could affect online
  play, say so.
- **That you ran the code review skill**, and the remarks it left open that
  you were unsure about.

## After you open it

- Keep "Allow edits by maintainers" on: I may push small changes, such as
  documentation edits, to your branch. Pull before you push again.
- Your commits are kept as they are, not squashed.
- The changelog credits you with "(contributed by your name)". Tell me which
  name you would like there.
