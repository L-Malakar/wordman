# Word-Man Help

The help page the **F1** key in the game opens. Word-Man is a fan-made
Pac-Man style arcade game for Windows: three game modes, unlockable skins
that dress the maze too, word puzzles, a snake-tail twist — everything
runs offline, nothing is collected, nothing is bought.

- Repository: <https://github.com/L-Malakar/Wordman>
- Report a bug: <https://github.com/L-Malakar/Wordman/issues/new?template=bug_report.yml>
- Request a feature: <https://github.com/L-Malakar/Wordman/issues/new?template=feature_request.yml>

---

## Quick start

1. Launch **Word-Man** (or `Wordman.exe` straight from the zip).
2. On the home menu press **PLAY**, pick a mode and go.
3. Eat the dots, dodge the ghosts, grab the four power pellets when a
   chase goes wrong.

## Controls

Every steering key can be rebound in **Settings → KEY BINDS**.

| Key | What it does |
| --- | --- |
| **Arrow keys / WASD** | Steer Pac-Man (rebindable) |
| **Gamepad** | Left stick / D-pad steers, A confirms, B goes back, Start pauses |
| **P or Esc** | Pause / resume |
| **M** | Mute / unmute |
| **- and =** (or mouse wheel) | Volume down / up |
| **F11 or Alt+Enter** | Fullscreen on / off |
| **Ctrl + 1 … 4** | Home menu only: jump the SKIN box to that slot (a locked skin still refuses) |
| **F1** | Open this help page in your browser |
| **Mouse** | Click any button; drag the volume bar; arrows/Tab + Enter work everywhere too |

## Game modes

### Classic
The pure arcade maze: 240 dots, 4 power pellets, fruit bonuses, tunnels
and four ghosts with their original personalities. Clear a level, the
maze flashes and the next one starts.

### Word Finding
*Unlocked by reaching **level 2 with 1000 points** in one Classic run.*

The slot machine draws a word and hides its letters in the maze instead
of some dots (plus a few wrong ones that cost -50). Collect every letter
to win the round. Collecting the word letter after letter — in order —
builds a streak that doubles the award every step: +100, +200, +400 …
A letter out of order still fills its slot and pays +100, but the streak
resets. Fast rounds pay a time bonus. Power pellets are in the maze as
usual.

### PAC-SNAKE
*Unlocked by reaching **level 4 with 2000 points** in one Classic run.*

Pac-Man meets Snake: every tile he leaves becomes a tail that follows his
exact path. The tail eats ghosts (+200 each) but kills *you* on touch.
It turns solid shortly after the head leaves a tile — while it is **blue**
(power-pellet phase) crossing is forgiven for everyone, and through the
last two seconds of that phase it **blinks the colour it wears while
solid** as the warning. The tail wears your skin — yellow for Pac-Man and
Ms Pack, cookie blue for COOKIE-MAN, silver for BAD-MAN. The
ghosts dodge the solid tail and refuse corridors it has sealed.

## Skins and missions

The SKIN box on the home menu cycles with **< >** (or **Ctrl+1…4**). An
unlocked skin is equipped the moment it shows; a locked one stays greyed
and points at its goal. Each locked skin hides behind a **mission** that
stays secret until one run reaches its **level + score gate**; after that
the box says TASK OPEN and the (i) page shows the N/M progress. Progress
and the equipped choice are saved across restarts.

| Slot | Skin | Mission | Reveal gate |
| --- | --- | --- | --- |
| 1 | PAC-MAN (classic) | — | — |
| 2 | MS. PACK | Clear levels 1-3 in ONE run without dying once (best attempt kept, N/3) | Level 3 + 1500 pts |
| 3 | COOKIE-MAN | Eat 50 ghosts in total, any mode (N/50) | Level 5 + 3000 pts |
| 4 | BAD-MAN | Eat 20 pickups in total, any mode (N/20) | Level 7 + 5000 pts |

A skin dresses more than the pac: MS. PACK paints the walls pink,
COOKIE-MAN paints them cookie gray, BAD-MAN paints them red — and the
HUD life icons and the intro cutscene wear the skin too. The frightened
ghosts join in during a power-pellet phase: pink for MS. PACK, white for
BAD-MAN (the classic skins keep the arcade blue) — and under COOKIE-MAN
the chased ghosts turn into **four chocolate-chip cookies** instead. When
a phase is about to end, the ghosts flash **each ghost's own colour** —
Blinky red, Pinky pink, Inky cyan, Clyde orange — instead of white, so
the warning shows exactly the body (or the ghost) that is coming back.
The scared eyes follow the body: coral on the darker colours, plain red
on BAD-MAN's white, so his glare never loses its eyes.

## Your profile

The **HIGH SCORE box** on the home menu opens the scores page; beside its
BACK button sits **PROFILE** — the game's whole history of you, just like
any other game's career page:

- a table per mode (CLASSIC / WORD / SNAKE): **runs** played (every
  attempt, retries included), **deaths**, **ghosts eaten** and the **best
  level** ever reached;
- the lifetime rows underneath: **dots** eaten, **power pellets**,
  **fruit**, **levels cleared**, **words won**, the PAC-SNAKE **tail
  kills**, **extra lives** earned at 10,000 points, and the **time
  actually played** (the clock runs only while the maze does — pauses,
  menus and dialogs never count).

The history lives in `profile.txt` and grows every run. RESET SCORES
wipes only the best-run files — the profile is history, and history
survives a reset.

**Opening it.** The home menu wears a **person icon in its top-left
corner** — level with the settings gear and the (i) icon on the right —
that opens the profile page straight from the title screen. The HIGH
SCORES page's **PROFILE** button opens the same page.

**Sharing it.** The profile page's **SHARE** button opens a **share
sheet**, the way other games hand a profile off:

- **COPY TEXT** puts the whole career on your clipboard as one
  paste-ready block — the headline sums the modes (runs, deaths, kills),
  then the best level per mode, the lifetime lines and the time played —
  and closes with the repo link, so whoever you paste it to can download
  and play too. The profile page answers COPIED TO CLIPBOARD! until you
  open it again.
- **WHATSAPP** and **TELEGRAM** open a chat with the whole card
  pre-filled;
- **TWITTER / X** posts a one-line summary (headline, best levels, the
  repo link); **FACEBOOK** and **REDDIT** share the repo link itself;
- **EMAIL** sends the card as the message body.

Every app row opens in your browser (or the app itself, if installed),
so those rows need an internet connection; COPY TEXT always works. BACK
— or Esc, or the gamepad's B — returns to the profile page.

## Settings

The gear on the home menu opens the settings page:

- **Volume row** — the speaker icon is the mute state (one click swaps);
  drag the bar or use the mouse wheel. The bar freezes while muted.
- **FULLSCREEN** — on/off (F11 and Alt+Enter work anywhere). Every
  resolution change goes fullscreen when the game is windowed.
- **RESOLUTION** — AUTO picks the biggest exact-4:3 window that fits the
  monitor; picking a size while on AUTO asks for confirmation first.
- **KEY BINDS** — rebind every steering key; the little arrow next to a
  bind puts that one action back to its default, RESET DEFAULTS restores
  everything.
- **RESET SCORES** — wipes every map's best run (asks first, cannot be
  undone).
- **UNINSTALL** — installed copies only; runs the installer's uninstaller.

The ABOUT page (the (i) beside the gear) links the source, the bug and
feature trackers, and has a CHECK UPDATE button.

## Saves and files

Everything the game remembers lives next to the exe under
`main/Data/User_data/`:

| File | What it holds |
| --- | --- |
| `highscore.txt` / `highscore_word.txt` / `highscore_snake.txt` | Best run per map |
| `profile.txt` | Your whole career: runs, deaths, kills, levels, wins, dots, time |
| `skins.txt` | Unlocked skins, mission progress, equipped skin, reveal gates |
| `modes.txt` | Word Finding / PAC-SNAKE unlocks |
| `keys.txt` | Rebound keys |
| `settings.txt` | Fullscreen flag and pinned windowed size |
| `sound_settings.txt` | Volume and mute |

Deleting a file resets just that part. RESET SCORES in settings is the
safe way to wipe scores.

## Troubleshooting

- **"Word-Man is already running"** — a copy is open somewhere (check the
  taskbar). One window at a time keeps the saves safe.
- **The game paused itself right after a fullscreen/resolution switch** —
  it should not any more; if it does, press P and keep playing (a real
  Alt-Tab still pauses on purpose).
- **An update dialog appeared and will not go away** — it is modal on
  purpose; UPDATE NOW opens the release page, LATER hides it for this
  launch.
- **A fullscreen switch failed** (unsupported size, monitor unplugged) —
  the game falls back to a windowed 800x600 instead of quitting; pick a
  friendlier size in RESOLUTION.
- **The key rebind refuses a key** — one key, one job: a key already used
  by another action is declined with a red note; pick a free key.

## For developers

The whole source builds with C++17 and [SFML 3.0.2](https://www.sfml-dev.org/);
`source_0.1.7.zip` on the releases page is the exact tree of this build.
Headless logic checks live in `scripts/` (`nav_check`, `motion_check`,
`snake_check`) — see `CONTRIBUTING.md`.
