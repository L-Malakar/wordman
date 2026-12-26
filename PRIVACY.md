# Privacy Policy — Word-Man

_Last updated: December 26, 2026_

Word-Man ("the Game") is a free, open-source desktop game. This policy explains
what the Game does with data on your computer and what it sends over the
internet. The short version: **the Game stores everything on your own machine
and has exactly one network feature — an update check against the project's
public GitHub releases. No accounts, no telemetry, no ads, no tracking.**

## 1. What the Game stores on your computer

The Game keeps a small amount of data so it can remember your progress between
sessions. All of it is written to plain text files inside the folder you run the
Game from, under `main/Data/User_data/`:

| File | Purpose |
| --- | --- |
| `highscore.txt` | Your best score in Classic mode |
| `highscore_word.txt` | Your best score in Word Finding mode |
| `highscore_snake.txt` | Your best score in PAC-SNAKE mode |
| `settings.txt` | Your window choice (fullscreen or windowed) |
| `sound_settings.txt` | Your sound volume and mute choice |
| `skins.txt` | Which skins you have unlocked and equipped, and mission progress |
| `keys.txt` | Your custom key bindings |

If you delete this folder, the Game simply starts fresh the next time you play.

## 2. The update check (the only network feature)

On every launch — and whenever you press CHECK UPDATE on the About page — the
Game sends a plain HTTPS GET request to GitHub's public API (`api.github.com`)
to read the project's release list. Here is exactly what happens:

- The request contains **no personal information**: no name, no e-mail, no
  account, no cookies, no device or advertising identifiers. The only
  identifying line is a generic User-Agent header (`Word-Man-Update-Check`),
  which GitHub's API requires from every client.
- The Game **receives release metadata** (version tags and download links) and
  uses it only to decide whether a newer version exists and to show the update
  dialog.
- An installer is downloaded **only if you personally click UPDATE NOW**. It
  comes from this project's official GitHub releases page, and running it
  closes the Game so the next launch is the new version.
- If the release your version belongs to has been removed from GitHub on
  purpose, the same check repeats one extra request against your version's
  release entry and then locks the Game behind an update dialog. These are
  still plain GET requests — nothing else is ever sent.
- A machine that is simply **offline** makes no useful request at all: the
  check fails quietly and the Game plays on normally.

## 3. What the Game does NOT do

- Gameplay is **fully offline**: the maze, the modes, the skins and the scores
  never touch the network. The update check in section 2 is the only internet
  traffic the Game can ever make.
- It collects **no personal information**: no name, e-mail, location, device
  identifiers or advertising identifiers are requested or stored.
- It shows **no advertising** and contains **no tracking, telemetry or
  analytics** of any kind. Crash information is written locally (section 4)
  and never uploaded.
- It does **not read any other files** on your computer beyond its own assets
  and the save files listed above.

## 4. Crash log

If the Game stops unexpectedly, it writes a short technical description of the
error to a file called `error.log` next to the executable so the problem can be
reported and fixed. This file never leaves your computer unless you personally
attach it to a bug report.

## 5. Children

The Game is suitable for all ages, contains no chat or online contact with
other players, and the update check sends no personal data, so no personal
data of children is processed.

## 6. Changes to this policy

If a future version adds any feature that touches this policy, the change will
be announced in the release notes and this file will be updated with a new
date.

## 7. Contact

If you have a question about this policy, open an issue at
<https://github.com/L-Malakar/Wordman/issues>.
