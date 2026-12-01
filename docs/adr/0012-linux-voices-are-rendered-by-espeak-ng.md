# Linux voices are rendered by eSpeak NG

Status: proposed (2026-12-01)

The voices need a backend that renders a line to memory (ADR-0008). On Linux Prism has three backends, Orca, Speech Dispatcher and Spiel, and none of them renders to memory in v0.18.2: Orca and Speech Dispatcher play the line themselves, and Prism's Spiel backend speaks through Spiel's own playback. The Linux branch of `a11y.cmake` therefore keeps Prism for the screen reader and renders the voices with eSpeak NG, linked directly, in `voice_espeak_linux.cpp`, behind the same `VoiceBridge` as Prism's backends.

## Considered options

- **The voices through the screen reader.** No new library, but one voice for everything, interrupting the menus' speech, outside the port's volume and the voices' queueing rules: what ADR-0008 set out to avoid.
- **Speech Dispatcher connections of their own**, one per voice with its own voice and rate, played by Speech Dispatcher. Two voices, but again outside the queueing rules and the master volume, and dependent on the user's speechd modules.
- **A Prism plugin backend wrapping eSpeak NG.** The same synthesis through Prism's plugin API, so the bridge would need no new class; more code for no gain while Prism is the only user, and better done in Prism itself.
- **Piper or another neural voice.** Larger, with models to fetch, and slower to render than the voices' worker wants.

## Consequences

- Linux builds need eSpeak NG's library and headers; it is packaged by every major distribution and is often already installed as Speech Dispatcher's default module.
- eSpeak NG has one synthesizer per process, so the bridge keeps each instance's voice and rate and applies them before each render; the voices' worker is the only caller.
- The defaults are an American English female variant for your voice and the male voice for the opponents', so the two differ by ear as Zira and Mark do on Windows.
- When Prism gains a Linux backend that renders to memory, the branch can name it as `A11Y_VOICE_BACKEND` and this file can go.
