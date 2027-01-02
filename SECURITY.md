# Security Policy — Word-Man

## Supported versions

| Version | Supported |
| --- | --- |
| 0.1.7 | ✅ |
| 0.1.6 | ✅ |
| 0.1.5 | ✅ |
| 0.1.4 | ✅ |
| 0.1.3 | ✅ |
| 0.1.2 | ✅ |
| 0.1.1 | ✅ |
| 0.1.0 | ✅ |
| older | ❌ (the project restarted at 0.1.0 — always use the latest release) |

## Reporting a vulnerability

If you find a security problem in Word-Man, **please do not open a public
issue describing it**. Report it privately instead:

1. Go to <https://github.com/L-Malakar/Wordman/security/advisories> and click
   **"New draft security advisory"**, or
2. Contact the maintainer [@L-Malakar](https://github.com/L-Malakar) through
   GitHub.

Include what you found, how to reproduce it (steps, input files), which
version you tested, and — if possible — an idea for a fix. You will get a
response within a few days, and once a fix is released you will be credited in
the release notes (unless you prefer to stay anonymous).

## What is in scope

Word-Man is a **single-player game** whose gameplay is fully offline; its one
network feature is the update check, which makes plain HTTPS GET requests to
GitHub's public API (`api.github.com`) and only downloads an installer when
the player personally clicks UPDATE NOW. Things worth reporting:

- The game reading or writing files outside its own folder
  (e.g. a crafted `word.txt`, save file or asset that causes buffer overruns,
  path traversal or arbitrary file access).
- Crashes or memory corruption triggered by malformed data files
  (`.gif`, `.svg`, `.ttf`, `.mp3`, save files).
- Anything that lets a malicious asset execute code.
- The update check acting on a **modified response** — for example one that
  points UPDATE NOW at something other than this project's official GitHub
  releases, or one that crashes the game. (Note: the check deliberately
  tolerates certificate warnings so MinGW-built exes can still reach GitHub;
  the check itself is advisory-only and the installer never runs without the
  player's click, but a hardening fix here is always welcome.)

## What is not in scope

- Cheating in the game or editing your own save files (your machine, your
  scores).
- Vulnerabilities in third-party dependencies themselves — report those
  upstream (SFML, stb_image, nanosvg), but a note in an issue here is also
  appreciated.
- The GitHub Actions build pipeline (report via GitHub itself).
