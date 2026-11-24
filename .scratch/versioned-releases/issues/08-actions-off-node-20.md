# 08 Move a11y.yml's actions off Node.js 20

Status: ready-for-agent
Type: task

Spec: `.scratch/versioned-releases/spec.md`, "The workflow". Found in the 0.1.0 release's tag build (run 45417039028).

## What happened

Every job of the 0.1.0 tag build carried an annotation: "Node.js 20 is deprecated", naming `actions/checkout@v4`, `actions/upload-artifact@v4` and `actions/download-artifact@v4` as targeting Node.js 20 and being forced to run on Node.js 24. The build passed, but GitHub is retiring Node.js 20 on its runners, and the fork's `.github/workflows/a11y.yml` uses all three actions, in the `ci-latest` path and the release path alike.

## What to do

- List each action `a11y.yml` uses (`grep -n "uses:" .github/workflows/a11y.yml`) and bump each to its current major version.
- Read each new major's release notes for breaking changes, the artifact actions above all (artifact names, merging, hidden files, paths), and adjust the inputs a major changed.
- Leave the base port's own workflows alone: they are disabled in the fork.
- Update the workflow's header comment only if a trigger's behaviour changes.

## Done when

- The change is committed on `dev` in its own commit and pushed on the maintainer's yes.
- The `ci-latest` run from that push passes with no Node.js 20 annotation (`gh run view <id>`).
- The release path (Check the release, Windows (x86_64), Draft the release) cannot run without a release: its steps are read against each action's changes, and the report says what was checked only by reading. The next release's tag build confirms it, with no Node.js 20 annotation.
