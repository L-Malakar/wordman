# Changelog

All notable changes to Word-Man are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.7] — 2027-01-02

Word-Man keeps **a profile of you** now — the history system every game
has: a new `profile.txt` in the same User_data folder records **every run
started, death suffered, ghost eaten and level reached** (per mode:
Classic, Word Finding, PAC-SNAKE) plus the **lifetime lines** — levels
cleared, Word Finding words won, dots eaten, power pellets, bonus fruit,
the PAC-SNAKE tail's kills, extra lives earned at 10,000 points and the
**time actually played** (pauses, menus and dialogs never run the
clock). The HIGH SCORES page (the top-bar score box on the home menu)
grows a **PROFILE button** beside BACK that shows the whole career; the
file is written at run events, never per frame, **RESET SCORES never
touches it** (history survives a score reset), and a two-process
roundtrip test guards the save.
A fresh game launched from SELECT MODE **starts with a clean death
counter again** — the mode-select start never reset `runDeaths` (only
the retry path did), so MS. PACK's levels-1-3-no-death mission inherited
the previous run's deaths and could never complete once any run had a
death on the board.
The README's screenshots were re-shot from the current build (SELECT
MODE's COMING SOON (i), Word Finding's four corner power pellets, the
settings' wordless sound row and its RESOLUTION row), and the version is
bumped to 0.1.7 everywhere — `version.h`, the installer, the README's
badges and links, the SECURITY supported-versions table and the bug
report template — with `Update/` carrying `v0.1.7.md`.
The PROFILE page grows a **SHARE button** beside BACK (wearing a share
glyph) that opens a **share sheet** — the way other games hand a profile
off, one centered column in the About page's shape: **COPY TEXT** keeps
the always-works clipboard route (the whole career as a paste-ready
block that closes with the repo link; the page answers **COPIED TO
CLIPBOARD!** until it is opened fresh again), and six app rows open a
pre-filled share in the player's own browser — **WHATSAPP** and
**TELEGRAM** carry the whole card into a chat, **TWITTER / X** posts a
one-line summary of the career, **FACEBOOK** and **REDDIT** share the
repo link, **EMAIL** sends the card as the message body. The home menu
wears a **person icon in its top-left corner** — level with the settings
gear and the (i) icon on the right (the same row, the same 24x12
button, the icon sitting at x 0..24 beside the HUD's blinking 1UP) —
that opens the career page directly from the title screen; Esc, B, BACK
and one-Esc-per-layer behave exactly like the key-binds overlay. The
headless nav check walks the icon's arrows, the SHARE | BACK pair and
the sheet's column.

## [0.1.6] — 2026-12-30

The RESOLUTION settings row gets **its own icon**, a **warning before
leaving AUTO** and **fullscreen on every resolution change**; Word Finding
gains an **in-order streak that doubles the letters' score**, the settings'
sound control becomes a **speaker icon at the left of the volume row**
with a crossed-speaker mute state, and Pac-Snake teaches its ghosts to
**dodge the tail** — a dodge that **switches off while a power phase runs**
— while the tail itself **blinks before it turns solid again** and **wears
the player's skin** (yellow, cookie blue or bad-man silver), and the
**frightened ghosts wear the skin too** — pink, cookie blue or bad-man
white during a power phase instead of the shipped blue, the loading
cutscene's frightened Blinky included — and the end-of-phase flash blinks
**each ghost's own colour** now instead of white.
FULLSCREEN wears **a different icon for ON and OFF**, the ABOUT page's
CHECK UPDATE button gets **its own magnifier** instead of sharing SOURCE
ZIP's tray arrow, the INFO and ABOUT pages gain a **HELP button** (the F1
page, one click, with an F1 icon), and the fourth skin slot stops teasing: **BAD-MAN** — a
silver pac with angry red eyes who paints the maze red — becomes a real,
unlockable skin, and COOKIE-MAN's mission now asks for 50 kills. Word
Finding **has its power pellets back**, the pause menu **wears the
settings' sound row** and gains **KEY BINDS and QUIT rows** for quick
access, **Ctrl+1…4 jumps the skin box** straight to a slot on the home
menu, **F1 opens the game's HELP page on GitHub**, and the pause menu's
volume row fits the pause column. Stability
fixes for the display switches ride along — including BAD-MAN's death
animation, which still wore the shipped yellow. No new assets and no new
DLLs —
the new icons are the same 9x9 pixel glyphs as every other menu icon, and
BAD-MAN is drawn in code over the shipped GIF, in the same style as every
other skin.

### Added

- **RESOLUTION has its own icon.** The settings row used to wear the same
  expand-corners glyph as FULLSCREEN, so the two display rows were hard to
  tell apart at a glance. RESOLUTION now draws a little monitor (screen,
  stand and base — `Panel::Icon::Screen`), while FULLSCREEN keeps the
  corners icon that has always meant it.
- **FULLSCREEN wears a different icon for ON and OFF.** The settings row
  used to show the same outward-corner glyph in both states. While
  windowed it still shows the **outward corners** (click = go fullscreen);
  while fullscreen is ON it shows a new glyph of the **same four corner
  weights with the spokes running inward** (`Panel::Icon::Compress`) —
  click = leave fullscreen. The row is rebuilt on every toggle (button,
  F11, ALT+ENTER), so the glyph always matches the FULLSCREEN: ON/OFF
  label beside it, and the RESOLUTION monitor stays untouched.
- **CHECK UPDATE has its own icon.** On the ABOUT page the CHECK UPDATE
  button wore the same arrow-into-a-tray glyph as SOURCE ZIP, so the two
  download-ish rows were easy to mix up. CHECK UPDATE now draws a
  **magnifier** (`Panel::Icon::Refresh`) — look for something — while the
  tray arrow stays on SOURCE ZIP alone. The update dialog's UPDATE NOW /
  TRY AGAIN keep the tray arrow: those really do download.
- **BAD-MAN joins the skin box.** The fourth slot stops being a black
  COMING SOON silhouette and becomes a real, unlockable skin: a **silver**
  pac (a metal coat, never the black tease) wearing **COOKIE-MAN's googly
  eyes gone wrong** — red eyeballs, a dark pupil, and two heavy brows
  slanting down toward the mouth: the scowl that names him. The maze wears
  him too: while BAD-MAN is equipped the walls turn **red** (pale red in
  the flash), the skin box preview and the HUD life icons go silver, and
  the intro cutscene's chase pac wears the silver body and the angry eyes
  in both scenes, exactly like COOKIE-MAN. Locked, he greys out like every
  other locked skin instead of the black silhouette.
- **BAD-MAN's mission: eat 20 pickups.** Every fruit eaten in any mode
  counts toward the lifetime total (N/20 on the mission page), and the
  unlock announces itself with the same popup and jingle as the other
  skins. The mission hides behind its reveal gate until one run reaches
  **level 7 with 5000 points** — the skin box shows LEVEL 7 + 5000 PTS
  until then, TASK OPEN after, and the (i) page says LOCKED with the same
  rule.
- **COOKIE-MAN's mission is now 50 kills.** The ghost total was 20; the
  target climbs to 50 (N/50). Progress already banked keeps counting up —
  a COOKIE-MAN already earned stays earned, a run still short keeps
  chasing the new number.
- **A warning before leaving AUTO.** Picking a size while RESOLUTION is
  still on AUTO opens the same WARNING! dialog the UNINSTALL button uses —
  red headline, the safe choice first, Esc and B close it: "RESOLUTION IS
  ON AUTO / THIS CHANGE IS NOT NECESSARY / AUTO FITS YOUR SCREEN BEST!".
  AUTO already measures the monitor and takes the biggest exact-4:3 window
  that fits, so the change is optional and the player gets the room to
  reconsider before CANCEL or CONTINUE decides.
- **The pause menu gains KEY BINDS and QUIT rows.** Rebinding a key or
  leaving the game used to mean resuming first and walking the settings
  page (or losing the run to reach the exit). Both now sit in the pause
  column itself — RESUME, RESTART, KEY BINDS, MENU, QUIT — so a rebind or
  an exit is one click away from the frozen game. KEY BINDS opens the
  rebind screen right over the dimmed maze, and BACK / Esc returns to the
  pause menu it came from (not to the settings page — there is none here);
  QUIT asks "DO YOU WANT TO EXIT?" first, exactly like the MENU row's
  "BACK TO THE MENU?".
- **Ctrl + 1…4 selects the skin slot on the home menu.** The skin box's
  < > arrows walk one slot at a time; a player who knows which slot they
  want can now jump straight there — Ctrl+1 is the classic pac, Ctrl+2
  MS. PACK, Ctrl+3 COOKIE-MAN and Ctrl+4 BAD-MAN. The same look-then-wear
  slide plays (the old skin glides out, the picked one glides in), an
  unlocked skin is equipped and saved the moment it shows, and a locked
  one answers with the usual buzz and stays greyed. The shortcut works on
  the bare home screen only — every page that covers the skin box keeps
  the number keys to itself, and a slot already showing does nothing.
- **F1 opens the game's HELP page on GitHub.** From the home menu or
  mid-run, F1 launches the browser at the repo's HELP page (a new
  `HELP.md` ships in the source tree: controls, the three modes, the
  skins' missions and gates, the saves' files and a troubleshooting
  list). Opening the browser blurs the game window, and a running game
  auto-pauses on that exactly like on an Alt-Tab; back in the window,
  play resumes where it was. While a KEY BINDS slot waits for its key,
  F1 is captured by the rebind like any other key. The INFO page lists
  the new keys ("SKIN: CTRL+1-4 / HELP: F1").
- **Word Finding pays double for collecting in order.** The letters of the
  word now build a streak: every letter collected letter after letter —
  each one being the letter the word waits on — doubles the award, so the
  popup climbs +100, +200, +400, +800 ... across the word. Any letter
  picked out of order still fills its slot (and is still worth its 100),
  but the streak breaks and the next letter is back to +100; a wrong
  letter keeps its -50 penalty and breaks the streak too. The streak is
  per word: a fresh word starts over at +100. (`WordMode::streak`, the
  award travels in `WordPickup::award`.)
- **The sound button is a speaker icon in the volume row.** The
  settings page used to spend a full-width row on SOUND: ON/OFF under the
  slider. The sound control is icon-only now and lives in the volume row
  itself — a full-width, wordless button whose speaker glyph sits at its
  LEFT edge, the volume bar stays centered in the row and the percentage
  reads on the right. The icon itself is the state: the speaking wave while
  the sound is on, a new crossed-speaker glyph (`Panel::Icon::Mute`)
  while it is muted — one click on the row swaps between them (the bar
  claims its own hits first, so dragging the volume never toggles). The
  pause menu wears the very same row now (see Changed), and
  the INFO page now explains the streak ("IN ORDER: +100 +200 +400...").
- **Pac-Snake: the tail blinks before it turns solid again — and wears the
  player's skin.** While a power-pellet phase runs, the tail is cyan and
  crossing it is forgiven. Through the phase's last two seconds the tail
  now **blinks the colour it wears while solid** — on the same beat
  the frightened ghosts flash, so the warning previews precisely what the
  tail turns back into instead of just saying that something is about to
  change. And that colour follows the skin now: the shipped yellow for
  Pac-Man and Ms Pack, **cookie blue** for COOKIE-MAN and **bad-man
  silver** for BAD-MAN — the same body colour the pac is recolored to
  (a new `Skins::tailColor`, carried into the trail at every fresh run;
  `SnakeTrail::setSolidColor`). The phase's cyan stays the passable
  signal. Blink over: the tail is solid again — in the skin's colour —
  and the old rule applies. (`SnakeTrail::draw`.)
- **The frightened ghosts wear the skin too.** A power pellet no longer
  always paints the ghosts the shipped blue: while a power-pellet phase
  runs, the scared body takes the equipped skin's own colour — Ms Pack's
  **pink**, BAD-MAN's
  **bright white** — the pale glare that stands out on his red
  maze; the classic skins keep
  the arcade blue, and COOKIE-MAN's scared look became the
  **cookies** of the cookie bullet below instead of any colour. The pale
  eyes stay pale, and the end-of-phase **flash wears the ghosts' own
  colours now** instead of white: the scared body blinks between the
  skin's colour and the colour each ghost is known by (Blinky red, Pinky
  pink, Inky cyan, Clyde orange — a new `GifAnimation::setFlashBody`, set
  once per ghost at load), so the warning previews exactly the body that
  is coming back. The
  frightened frames are rebuilt from the kept base frames at every fresh
  run for **all four walking directions** — no new assets, the same GIFs
  recolored in code (`GifAnimation::setScaredBody` ->
  `Ghost::setScaredBody` -> `EnemyManager::setScaredColor`, the colour
  from a new `Skins::scaredColor`). The right-facing animation is a
  mirrored copy of the left-facing one (`GifAnimation::mirrorFrom`), and
  the copy now carries the kept base frames too — before the fix, a
  scared ghost walking right silently kept the shipped blue on every
  skin.
- **HELP joins the INFO and ABOUT pages.** Both pages carry a **HELP
  button** now — a half-width row beside BACK wearing a new **F1 icon**
  glyph (`Panel::Icon::F1`) — and it opens the very page the F1 key opens
  (`HELP.md` on GitHub; the address lives in one shared constant now). The
  INFO page is the page that documents the shortcut, so it wears the
  button too; on ABOUT the button stays clickable even when the update
  check says the machine is offline, like the F1 key itself. The arrow-key
  cone test in `scripts/` walks both pages.
- **The loading cutscene wears the enemy skin too.** The frightened
  Blinky of the second chase used to stay the shipped blue while the pac
  beside it already wore the skin: it takes the skin's scared look now
  (the same rebuild the in-game ghosts get — pink for Ms Pack, the
  **cookie** for COOKIE-MAN, bad-man white, the arcade blue for the
  classic skins). The cutscene's right-facing copy carries its kept base
  frames with the mirror (`GifAnimation::mirrorFrom`), so the rebuild
  reaches it too.
- **Pac-Snake: the ghosts dodge the tail.** The ghosts read the trail
  through a probe (`EnemyManager::setTrailProbe` ->
  `SnakeTrail::solidCellAt`) while picking directions: a step onto a
  solid segment is refused outright, a step into a pocket the tail has
  already sealed is refused too (a flood-fill from the next tile finds the
  trap), and when nothing ahead is safe the ghost turns back the way it
  came and waits for the tail to melt. Only a ghost sealed in from every
  side — which only the player can arrange — still meets the tail, so the
  200-point tail kills become earned traps instead of ghost suicides. The
  probe follows the colour: while a power-pellet phase runs it answers
  false for every tile, so the ghosts **do not dodge the blue tail** —
  they walk it like any corridor, exactly like Pac-Man, and the tail
  kills nobody while it is blue; once the phase ends (after the blink)
  the tail is solid again — in the skin's colour — and the dodge resumes.
  Eyes and
  house ghosts are exempt (the tail cannot hurt them), and outside
  Pac-Snake the probe is always false, so Classic and Word Finding keep
  the exact arcade behaviour.
- **COOKIE-MAN's power phase turns the chased ghosts into cookies.**
  Under the COOKIE-MAN skin a power pellet no longer recolors the four
  ghosts — it **replaces** them: the frightened bodies become plain
  **chocolate-chip cookies** (the sticker art the skin teases), a golden
  disc with a darker baked edge, a pale top-left highlight and five
  hand-placed chips, drawn entirely in code like every other skin
  decoration — no new assets (`GifAnimation::setCookieBody`). Every
  other frame sits one pixel lower, a small bob that keeps the cookie
  alive while it waddles down a corridor. The end-of-phase flash keeps
  its job: each cookie blinks back into **the ghost's own colour**
  (Blinky red, Pinky pink, Inky cyan, Clyde orange), so the warning
  still previews exactly the body that is coming back. The look is
  wired at every fresh run like the scared colour
  (`Ghost::setCookieBody` -> `EnemyManager::setCookieBodies`; the
  coloured-ghost look returns for any other skin), and the loading
  cutscene's frightened Blinky wears the same cookie, so the chase
  previews the run.

### Changed

- **Picking a resolution goes fullscreen.** The old rule was "a pinned size
  lives in the windowed mode": choosing a row while fullscreen silently
  dropped the game back to a window. Now a player who picks a size wants to
  see it — every resolution change puts the game into fullscreen when it is
  not already, and the choice is saved for the next launch (`applyResPick`).
  Switching to windowed later (FULLSCREEN: OFF or F11) still honors the
  pinned size.
- **The settings page packs one row tighter.** With the sound button moved
  onto the volume-bar row, every row below it (FULLSCREEN, RESOLUTION,
  KEY BINDS, RESET SCORES, UNINSTALL, BACK) moved up one slot, and the
  volume bar itself is a little shorter to make room for the speaker.
  The bar itself stays centered on the page (exactly where it always was)
  with the speaker at the row's left edge and the percentage on the right,
  and arrow-key navigation walks the page top to bottom exactly as before
  (verified by `scripts/nav_check.cpp`, updated to the new layout).
- **The pause menu wears the settings' sound row.** The pause menu's
  volume control was the old pattern the settings page outgrew: a bare
  slider under a VOLUME label plus a full-width SOUND: ON/OFF button
  below it. The paused menu now carries the exact row the settings page
  built — the speaker glyph at the LEFT edge, the volume bar centered in
  the row, the percentage on the right, and the icon as the state (the
  speaking wave while sound is on, the crossed speaker while muted). One
  click swaps mute, a drag sets the volume, and the bar freezes while
  muted, just like in settings; the freed rows carry KEY BINDS and QUIT
  (see Added). Arrow-key navigation walks the whole column top to
  bottom (`scripts/nav_check.cpp` updated to the new layout).
- **Word Finding has its power pellets back.** v0.1.5 stripped the four
  power pellets out of Word Finding to make it the hard mode; that
  experiment ends here and the mode plays whole again — the pellets sit
  in their corners in every mode now, a bite still turns the ghosts
  scared (in the skin's frightened colour — see Added), and the pellets
  count toward the level clear like everywhere
  else. The word letters never replace a pellet (letters only ever take
  food dots), and nothing else in the mode changes — same words, same
  slot machine, same scoring, plus the old escape hatch. The
  `EatSystem::setPowerPellets` switch is gone entirely instead of being
  wired off: one less special case.
- **One chooser dresses the enemies now — and the skin box dresses them
  the moment a skin is worn.** The frightened look was picked by the same
  if-cookies-else-colour branch copied at three fresh-run sites; a new
  `EnemyManager::applySkin(Skin)` makes the pick in exactly one place
  (cookies under COOKIE-MAN, `Skins::scaredColor` for everyone else) and
  all three sites call it. Equipping a skin on the home menu passes
  through the same chooser now — the frightened ghosts and the snake tail
  take the new skin the moment it is worn, not only from the next run on
  (every fresh run keeps re-dressing them, so the runs stay correct even
  when the equip happened elsewhere).

### Fixed

- **The pause menu's volume row fits the pause column.** When the sound
  row moved into the pause menu it kept the settings page's width (152),
  so it stuck out of the pause column's 116-wide buttons. The row now
  wears the pause column's own button size — same frame, same edges as
  RESUME / RESTART / KEY BINDS / MENU / QUIT above and below it — and the
  volume bar shrinks and shifts right a little so the percentage still
  reads inside the row's frame. Nothing about the behavior changes: one
  click toggles mute, a drag sets the volume, the bar freezes while
  muted.
- **BAD-MAN's death animation wore the shipped yellow.** The death GIF
  gets the same pixel recolor as the movement GIF, but the frame picker
  only tested for COOKIE-MAN — so BAD-MAN died in the classic yellow body
  while his movement, his HUD icons and the intro cutscene all wore the
  silver. Both recolor skins wear their own body through the whole death
  animation now. The audit of every other skin branch (movement frames,
  HUD life icons, menu preview, loading cutscene, maze walls, eye
  overlays) found them all already skin-aware — the death picker was the
  one gap.
- **BAD-MAN's frightened eyes washed out on his white body.** The scared
  recolor paints the near-white eye pixels coral (255,184,174) — pale eyes
  on a pale ghost — but BAD-MAN's frightened body is the bright white
  glare, and coral on white is nearly invisible: his scared ghosts became
  a featureless blob. The recolor picks the eye colour by the body now:
  coral on every darker body (the arcade blue, Ms Pack's pink, cookie
  blue, and each ghost's own colour for the flash), **plain red** on a
  light one — the contrast the white body needs. The white blink copy
  ships the same way (the shipped end-of-phase flash is the classic white
  with red eyes again, before each ghost dresses it in its own colour),
  and the unused white-variant branch of the recolor is gone with it
  (`GifAnimation::setScaredBody` / `setFlashBody` share one rule now).
- **Ms Pack's bow vanished in the loading cutscene's second chase.** The
  big Pac-Man of the second scene kept his decorations only when his body
  was recolored (cookie blue, bad-man silver) — MS. PACK came back for the
  big chase without her bow, while the first chase dressed her fine. Both
  chases dress every non-classic skin now, so the bow travels with her
  (`LoadingAnimation::draw`).

- **The README's LICENSE badge was a dead end.** The little MIT badge at
  the top of the README page had no link behind it — it opens the repo's
  `LICENSE` file now — and the Developer section gained the developer's
  GitHub avatar above the credits, linked to the profile.
- **The invisible update dialog could lock the whole title screen.** The
  one-click update dialog is modal — every click and every key goes to it —
  but it was never drawn on the title screen (only in game). When the
  background updater reported a new release (or a failed check with a
  version, or this build's release being revoked) while the player sat on
  the title, an *invisible* dialog swallowed every click: PLAY, INFO, QUIT,
  the settings gear — nothing answered, and there was nothing on screen to
  explain why. The dialog now draws on the title screen like it already did
  in game.
- **One Esc press closes one layer.** Pressing Esc on a dialog opened from
  the RESOLUTION, SETTINGS, KEY BINDS, INFO, ABOUT or SCORES screen used to
  close the dialog *and* the screen under it in the same press — the
  Esc handler chain never stopped after consuming the key. Every branch now
  tests `escConsumed`, so Esc on the new AUTO warning (opened over the
  RESOLUTION page) returns to the RESOLUTION page instead of two screens
  back.
- **Fullscreen/resolution switches can no longer crash the event loop.**
  Every switch (FULLSCREEN button, F11, the RESOLUTION page) tore the OS
  window down and built a new one *while SFML was still delivering that
  window's events* — the pattern behind the random crashes and the mouse
  going dead right after a switch. The switch is now a request: the flag
  answers at once (labels, saves), and the window itself is rebuilt in one
  place per frame, before events are polled — never inside event delivery.
- **A failed display switch falls back instead of quitting.** If the
  fullscreen switch fails (unsupported mode, monitor unplugged mid-game),
  the game now reopens windowed at 800x600 and keeps running — before, the
  window simply closed and the process ended, which looked like a crash.
- **Changing the display no longer auto-pauses the run.** The switch blurs
  the window for a moment, and the auto-pause read that as Alt-Tab: the
  game froze right after every fullscreen/resolution change. A short grace
  period (1.5 s) after each switch ignores focus blips — Alt-Tab still
  pauses as before.
- **A slider drag never survives a display switch.** The volume bar was
  being dragged when the window was rebuilt stays put; the stuck-drag state
  is cleared with the switch.

## [0.1.5] — 2026-12-24

Three changes: **only one Word-Man window at a time**, **Word Finding loses
its power pellets** (the easy mode becomes the hard mode), and the game now
**keeps itself current with a one-click updater**.

### Added

- **Single-instance launch guard.** Launching Word-Man while the game is
  already open no longer starts a second copy on top of the first — two
  windows meant two games writing the same save folder, and high scores
  and settings could be lost. The first launch claims a named Windows mutex;
  any later launch sees it, shows a friendly note ("Word-Man is
  already running — check the taskbar for the Word-Man that is already
  open") and exits before a single asset is loaded. The OS releases the
  mutex when the game process ends — clean quit, crash or kill — so a
  game closed from the Task Manager never locks you out of the next
  launch. The mutex name is deliberately not versioned: two different
  Word-Man builds cannot run side by side either. No new assets, no new
  DLLs — one small Windows-only block at the top of `main()` (with the
  mutex released on every exit path by a tiny RAII holder), compiled out
  entirely on other platforms.
- **No power pellets in Word Finding.** The four power pellets
  were what made Word Finding the easy mode: every ghost chase could be
  ended with one bite. The hard mode has none — the ghosts stay dangerous
  from the first dot to the last, no frightened phase can ever start, and
  the level clears on the food dots and word letters alone. Classic and
  PAC-SNAKE keep their pellets; nothing else in the mode changes — same
  words, same slot machine, same scoring. (`EatSystem::setPowerPellets`,
  wired from the mode pick and applied at every maze reset.)
- **High scores page with per-map resets.** The HIGH SCORE in the top
  bar of the title screen is a button now: clicking it opens a page
  showing the best run on each of the three maps side by side (Classic,
  Word Finding, PAC-SNAKE). Every row carries a small trash icon that
  wipes that map's best — a confirm asks first, scores never come back —
  and a RESET ALL button clears all three at once, the same wipe the
  Settings screen has always offered.
- **Round of small fixes.** An offline machine settles the update check
  in seconds now (WinHTTP timeouts instead of hanging on "CHECKING
  GITHUB..."), and if the network stack still stalls the game itself
  declares the check dead after 15 seconds — the About page always lands
  on "CHECK FAILED - OFFLINE?" instead of what looks like a frozen
  screen. Dying in Word Finding and restarting with the ENTER key rolls
  the word slot again, like the RETRY button does; and the high-scores
  page's RESET ALL label no longer runs into its icon.
- **Skin missions.** The skins are earned by missions now instead of the
  easy level+score goals: MS. PACK wants levels 1-3 of one run without a
  single death (best attempt kept, shown as N/3), and COOKIE-MAN wants 20
  ghosts eaten in total across all modes (N/20). A locked skin's box
  carries a small (i) in its corner that opens the mission page with the
  live progress, and a fourth slot teases a COMING SOON skin. The About
  page's browser links go dull and unclickable when the update check
  reports the machine offline.
- **Round of follow-ups.** Pressing CHECK UPDATE on an offline machine no
  longer ends with the modal update dialog covering the About page — a
  bare failed check only writes its verdict on the page now (a failed
  DOWNLOAD still keeps the dialog with TRY AGAIN). The COMING SOON skin
  wears a black silhouette and its info page just says "COMING SOON!!",
  and a locked skin's mission stays secret behind a goal: the box shows
  LEVEL + PTS, the info page says LOCKED until one run reaches that goal,
  then the real mission with its N/M progress appears.
- **REVERSE teases on the mode select.** A fourth slot — REVERSE — sits
  under PAC-SNAKE, dull and unclickable, described as COMING SOON until
  the mode itself arrives (BACK moved down to make room).
- **Docs refresh.** The README now covers the skin system, the key
  bindings, the REVERSE teaser and the removed-version forced update, and
  the file tree lists every v0.1.5 system. PRIVACY and SECURITY describe
  the update check honestly — the one network feature the game has —
  instead of claiming the game is fully offline.
- **Click the volume toast to mute.** The wheel already steps the volume
  and pops the toast; now one click on that toast toggles mute/un-mute —
  the toast stays up and swaps to MUTED in red until you click again, and
  the click never leaks to whatever sits under the toast.
- **License and docs polish.** The tagline line is gone from the README and
  a Developer section introduces the maker of the game with the other
  projects on the GitHub page. LICENSE keeps the same MIT grant but is
  customized for Word-Man: the copyright in the developer's name and a
  plain-words guide to what the license means for the code, the assets
  and forks. The file itself is plain text again — the installer wizard
  shows it raw, so markdown symbols would have printed as-is.
- **Modes are earned now.** SELECT MODE opens with Word Finding and
  PAC-SNAKE locked: dull buttons with a red LOCKED tag, and each locked
  row carries its own (i) button on the right, close to the button. It
  opens a per-mode Minecraft-style info page (same style as the skin
  mission box, quick fade in and out) spelling out the rule — 1000
  points and level 2 in one Classic run for Word Finding, 2000 points
  and level 4 for PAC-SNAKE. An unlocked row needs no explaining, so its
  (i) disappears; Classic never has one. The fourth slot only says
  COMING SOON and its (i) opens a page that only says COMING SOON!! —
  no name, no details until the mode itself arrives. The check runs the
  moment a level is cleared, unlocks are permanent (saved in modes.txt)
  and RESET SCORES never takes them away.
- **The volume bar respects mute.** Dragging the volume slider, or
  scrolling the wheel, still changed the volume while the sound was
  muted. Now the slider, the volume arrow keys and the mouse wheel do
  nothing while muted — unmute first, then set the level.
- **The skin info page is a Minecraft-style text box now.** The (i)
  page's content sits in a dark slab with the classic purple rim, and
  the box fades in and out quickly on click instead of vanishing the
  moment it closes. Opening or closing it replays no slow slide-in
  anymore — the quick fade is the whole transition.
- **Optimizer pass.** The text renderer built a fresh sf::Text object for
  every string it drew — dozens of small allocations per frame, on every
  screen, for the whole life of the game. One scratch object is now reused
  in place (drawing is single-threaded and the font never changes), so all
  menus render with no per-frame allocation churn. Shipped size stays
  packed: the release build compiles -Os with stripped symbols and
  gc-sections, and CI UPX-packs the binaries.
- **Removed-version guard.** Every update check now also asks GitHub
  whether the running build's own release still exists. If that version
  was removed on purpose, the game locks behind an UPDATE REQUIRED
  dialog — UPDATE NOW (fetches the release that remains) or EXIT GAME,
  no LATER this time. An uncertain network answer (timeout, rate limit)
  never locks the game out, and an offline machine keeps playing until
  the check can actually prove the removal.
- **Another round of follow-ups.** The volume toast fades in once per
  appearance — spinning the mouse wheel to change the volume no longer
  makes it flicker out and back on every step. The locked skin's (i)
  page actually shows now (the draw chain skipped it), and once a run
  reaches a skin's goal the box swaps LEVEL + PTS for TASK OPEN.
- **Auto-update with one click.** On every launch a background thread
  (WinHTTP, never blocking a frame) asks GitHub whether a release newer
  than this build exists. If it does, a dialog offers the update: UPDATE
  NOW downloads the new `Wordman_v<version>-setup.exe` to %TEMP% (with a
  live percentage), starts the installer and closes the game so the files
  can be replaced; LATER stays quiet for this launch. A failed download
  offers TRY AGAIN; a failed check (an offline PC) stays silent. The
  About page also carries a CHECK UPDATE button: one click re-runs
  the check on demand and prints the verdict right on the page (latest,
  new version, or failed). The
  version compare is numeric ("0.1.10" beats "0.1.9"). One new module
  (`update_checker`), one new system link (`winhttp`, ships with Windows —
  still no new DLL in the package).
- **Word Finding guides the hunt.** The letter the word needs next blinks
  in a yellow frame in the maze, one letter at a time: for APPLE the frame
  points at A first, then P, then the second P, then L and E. Every tile
  still carrying that letter blinks (either P is grabable), wrong decoy
  letters never blink, the matching slot blinks in the word bar too, and
  the frame disappears once the word is complete. Grabbing letters in
  another order still works - the frame always shows the letter the word
  waits on next.
- **A RESOLUTION setting.** The settings menu gains a RESOLUTION row:
  by default it says AUTO, which measures the monitor and picks the
  biggest exact-4:3 window that fits it comfortably (taskbar and title
  bar respected). Clicking the row opens a RESOLUTION page - the way
  other games do it: every size the game supports is its own button
  (AUTO, then the whole classic ladder - 640X480, 800X600, 1024X768,
  1280X960, 1600X1200, 1920X1440, 2560X1920 - the OS simply clips a
  window bigger than the screen), the live
  choice carries the check mark, picking a row applies it at once and
  BACK or ESC hands back to the settings. The pick is remembered in
  settings.txt next to the fullscreen flag; leaving fullscreen now
  honors it instead of snapping back to 800x600, and a size chosen while
  fullscreen drops the game into a window right away.
- **An Update folder.** The version note for the GitHub release lives
  in the repository now (Update/v0.1.5.md), so the release text ships
  with the source it describes.

## [0.1.4] — 2026-12-21

New game mode: **PAC-SNAKE** — Word-Man and Snake merged into one maze,
built from a player feature request ("along with Pac-Man there is another
popular game, Snake... why not merge them together"). No new assets, no
new DLLs: the mode is pure code on top of the existing maze, ghosts and
audio, and the download grows by roughly the size of the code alone.

### Added

- **The PAC-SNAKE mode** (third button on SELECT MODE). Pac-Man plays by
  the classic rules — same maze, same 240 dots and 4 power pellets, same
  four ghosts, same tunnel — but every tile he leaves becomes part of a
  **tail** that follows his exact path:
  - **Ghosts die on the tail.** A ghost body that touches a solid tail
    tile is eaten exactly like a frightened catch: eyes run home along
    the maze, +200 points each (flat — the 200/400/800/1600 chain stays
    pellet-exclusive), the eaten sound plays and the score popup shows.
    Eyes and house ghosts are exempt; ghosts do not route around the
    tail — the map changes, the minds do not.
  - **You die on your own tail.** Entering a solid tile costs a life,
    through the same freeze/die/respawn flow as a ghost catch. Two
    softeners keep it fair: a tile only becomes **solid 0.4 s** after the
    head left it (turning around into the tile behind you is never an
    unfair death), and while a power-pellet phase runs, self-crossing is
    **forgiven completely** — the tail turns cyan to show it.
  - **The tail is a creature that needs feeding.** Every dot grows it by
    3 tiles (up to a cap of 60 — about a quarter of the corridor
    network), and one tile melts away every 1.5 s, so a long tail must
    be earned and kept. Difficulty rises from your own success: by the
    last hundred dots the maze is a lattice of your own body.
  - **The tunnel breaks the tail** — the wrap is a jump, so nothing is
    drawn or collides across the maze edge. A new life, a new level and
    a new game all start with an empty maze.
  - **Own high score file** (`highscore_snake.txt`, wiped by RESET
    SCORES like the others), and the level flow matches Classic: no slot
    machine, straight to the next level. The HOW TO PLAY screen lists
    the mode.
- **Smooth motion across the whole UI** (new `motion` module, zero assets):
  every menu now behaves like a modern fan-made remake while the maze keeps
  its arcade snappiness:
  - **Buttons swell and glide.** Hovered and keyboard-highlighted buttons
    ease up to 6% larger, and the highlight frame glides between buttons in
    about 120 ms instead of jumping.
  - **Panels rise into place.** Every menu screen slides up ~10 px while
    fading in when it becomes the active screen (mouse hit-testing uses the
    settled position, so clicks never miss during the animation).
  - **Scene dips.** Swapping whole screens — game ↔ menus, death screen,
    level clear, the slot machine — dips to black for a beat (~0.22 s) and
    softly releases, instead of cutting.
  - **Score popups drift and fade**, and the volume toast fades in and out
    instead of popping.
  - All easing is frame-rate independent (verified by a dedicated headless
    check, `scripts/motion_check.cpp`): the same wall-clock time produces
    the same motion at 30 or 240 fps, and menus animate on real time so
    they keep moving while the game is paused.
- **Tab and directionally accurate menu navigation.** Tab steps through
  the buttons (Shift+Tab backwards), and the arrow keys — together with
  the gamepad stick and D-pad — now move the highlight SPATIALLY: the
  nearest button inside a 45° cone around the pressed direction wins, so
  Up/Down stay inside their column and Left/Right inside their row on
  every screen, including the two-column KEY BINDS grid. Arrows used to
  walk the buttons in list order, which wandered sideways in any layout
  wider than one column. The cone tolerance also guarantees no button is
  ever unreachable: a hop inside the cone always shortens the distance to
  any target, so a diagonally placed button (RESET DEFAULTS under the KEY
  BINDS grid) is one press away along its dominant axis — the first
  scoring rule orphaned exactly that button, which `scripts/nav_check.cpp`
  proves and prevents. A direction press on a fresh screen enters the
  menu from that edge, a direction with no neighbour keeps the highlight
  where it is, and a step that moves the highlight ticks (a no-op stays
  silent). Pause and settings keep Left/Right as the volume keys.
- **The skin system: three Pac-Man looks, earned and worn.** A skin zone
  on the title screen cycles Classic, **Ms Pack** and **Cookie-Man** with
  < > — the preview slides, and an unlocked skin is worn the moment you
  land on it: the maze runner, the HUD life icons, the menu preview, the
  loading chase and the maze walls all switch at once. Ms Pack wears a
  red bow and Cookie-Man googly eyes that look where he faces; both are
  drawn as shapes over the shipped frames, and the cookie body is the
  shipped texture recolored pixel by pixel (a plain sprite tint would
  turn the yellow body green, not blue). Skins are earned in any mode
  when ONE run reaches the goal line shown under the locked skins:
  level 3 with 1,500 points for Ms Pack, level 5 with 3,000 for
  Cookie-Man. The equipped choice and the unlock flags live in
  `main/Data/User_data/skins.txt` and survive restarts.
- **The maze dresses with the skin.** The wall color follows the equipped
  skin — Classic keeps the shipped maze blue (33,33,255), Ms Pack paints
  the walls pink (252,116,190), Cookie-Man a cookie gray (152,148,140) —
  and the power-pellet wall flash switches to a pale variant of each.
  Only the shipped wall-blue pixels are repainted (the pink dots and the
  ghost-house door keep their color) and collision is untouched (the
  hitbox reads the original image). The repaint runs at boot, at every
  run start, and instantly on every skin change in the menu, rebuilding
  the three maze textures from the stored source image.
- Gameplay is unchanged for the other two modes: Classic and Word
  Finding play exactly as before (the tail exists only while PAC-SNAKE
  runs).

### Fixed

A full code audit (memory management, logic bugs, security) landed in the
same release, before the mode shipped:

- **RESET SCORES undid itself.** The HUD follows the run score every
  frame and raises the high score from it; after wiping, the last run's
  points raised the high score right back, and quitting re-saved it.
  The wipe now also zeroes the run score, so a wipe is always a wipe.
- **SVG size clamp** (fruit pickups): a corrupted or malicious SVG that
  declared a huge width hit an undefined float→int cast before the size
  check; sizes are now clamped to 2048 px (and 4 M pixels) before any
  cast, and a failed rasterizer allocation is handled.
- **GIF size caps** (Pac-Man and ghost sprites): files above 32 MB are
  rejected before the decoder call (a >2 GB read would truncate the
  byte count to a negative int), and decoded animations above 64 M
  pixels are rejected before any textures are built.
- **Letterbox guard**: a zero-sized window (minimized) produced a NaN
  viewport; the view is now kept as-is instead.
- **The volume toast sat at the window corner.** The little VOLUME/MUTED
  box is drawn through the HUD panel, which never runs its draw pass on
  menu screens — and the slide-in draw origin was only refreshed inside
  that pass. Before the first game rendered, the box therefore appeared
  relative to the window corner instead of the centered maze position
  (v0.1.3 read the settled origin directly and never had this bug). The
  draw origin is now computed on the fly from the appear state, so
  anything drawn through a resting panel (today the volume toast) lands
  in the right place on any screen, at any time.
- **The confirm dialogs hijacked the arrow keys.** RESET SCORES and
  UNINSTALL open their Yes/No dialogs on top of the settings screen (and
  RESTART / MENU / EXIT on top of pause) without clearing those flags
  behind the overlay, so the menu code still treated Left/Right as
  volume keys while the dialog was up — the two answers were unreachable
  by arrows. Left/Right are now volume keys only when the pause or
  settings panel is the active screen; the dialogs and the KEY BINDS
  screen navigate instead (the gamepad stick follows the same rule).
- **The equipped skin reset to Classic on every restart.** The
  `skins.txt` loader read only the first digit of every value as a 0/1
  flag, so the saved `selected=2` (Cookie-Man) loaded as 0 — Classic —
  at each boot; Ms Pack (`selected=1`) survived by coincidence, which
  made the reset look random. Values are now parsed as full integers
  (malformed lines are skipped), and the save also re-creates the user
  folder if it was deleted mid-session. Verified by a two-process
  roundtrip test (`scripts/test_skins_roundtrip.cpp`): pick a skin,
  restart, the skin comes back.
- **The maze shrank into the top-left corner.** The wall-color repaint
  re-created the maze sprites, and a fresh sprite starts at scale 1 and
  position (0,0) — wiping the fitted scale and position, so after the
  first repaint the walls were drawn 1:1 in the corner while dots,
  ghosts and the HUD stayed put. The sprites are now created only on
  the first build; every later repaint swaps the texture pixels in
  place and keeps the fitted transform.
- Small comment cleanups where earlier edits had left two comments on
  one line (no behavior change).

## [0.1.3] — 2026-12-17

Optimization release: the same game, 45% lighter. No gameplay changes —
every asset was re-encoded losslessly, verified imperceptible, or replaced
by code that builds it, and every structural duplicate is gone.

### Changed

- **The assets are 45% smaller** (2.18 MB → 1.21 MB). What was done, and
  how it was verified:
  - **Fonts are subset to the exact rendered charset** — the 91 printable
    characters that occur in the code's strings and the word list, not the
    full 95: PressStart2P 116 KB → 20 KB, the three Crackman faces
    136 KB → 34 KB. The game never renders anything outside that set
    (checked by scanning every string literal).
  - **Every sound re-tested between 48 kbps mono MP3 and Vorbis q1 mono
    OGG, smaller wins per file** — MP3 for the short blips (Vorbis pays
    about 3 KB of header overhead per file), OGG for the 7.4-second pause
    heartbeat. The generated UI sounds became mp3 too (5 WAV → 5 MP3,
    25 KB → 6.6 KB). Music stays Vorbis q3 stereo — lossless FLAC
    measured 11x bigger, the wrong tool for size.
  - **The three music loops re-encode to Vorbis quality 3, stereo kept**
    (1.45 MB → 0.96 MB) — transparent for chiptune content.
  - **The pellet, power-pellet and maze images are palette-packed
    pixel-exactly** (their sources use only 2-3 colors).
  - **logo.png is re-paletted to 256 colors** (64 KB → 6.7 KB). A pixel
    comparison against the original shows the worst channel difference is
    31/255 on a handful of anti-aliasing edge pixels and nothing above
    that — invisible at icon size.
- **One maze image, one decode.** `map.png` (walls only) shipped as a
  byte-identical copy of `map/map_full_.png`. The game now loads the one
  maze file once and derives both other variants in code: the walls-only
  texture (the dots masked out) and the white flash texture (wall pixels
  recolored). The decoded maze image is also shared by the renderer
  (`Map`) and the hitbox (`MapBox::buildFromImage`) instead of each
  reading the file separately.
- **One Pac-Man movement GIF.** The four direction GIFs were the same
  size and simply face different ways, so the game now ships
  `Pac-Man-move.gif` (the right-facing one) and rotates the sprite
  0/90/180/270 degrees — the way the original arcade animated him. The
  loading-screen chase draws him rotated for its leftward run; the death
  GIF is untouched (it spins by itself).
- **One enemy sprite set for all four ghosts** (16 files → 3). The ghost
  sprites differ only by body color: their eyes are pixel-identical and
  their left/right frames are pixel-exact mirrors (both verified against
  the shipped files). The game now ships one Blinky-red set
  (`enemy/enemy_up.gif`, `enemy_down.gif`, `enemy_side.gif` — the
  smallest per direction) and mirrors the right-facing frames and
  recolors the body to each ghost's color at load time, using the exact
  colors sampled from the old sprites — every ghost renders
  pixel-identical to 0.1.2.
- **The executable is built for size now** (same behavior, same flags in
  `build.bat` and CI): `-Os` optimize-for-size instead of `-O2`, `-s`
  strips every symbol from the binary, `-ffunction-sections
  -fdata-sections -Wl,--gc-sections` drops unreferenced code, `-fno-rtti`
  (the game uses no `dynamic_cast`/`typeid`) and `-flto` link-time
  optimization. Exceptions stay enabled — the main error wrapper catches.
- **CI packs the binaries with UPX and prints a size report** — every run
  now logs the raw exe size, the six biggest DLLs, per-folder asset totals
  and the staged total, then packs the exe and DLLs (`upx --best`), so the
  zip and installer shrink too. UPX-packed files start a hair slower and
  can trip a few antivirus scanners; the packaging step documents how to
  ship unpacked instead.

### Removed

- **`graphic/game/map.png`** — the duplicate maze file. The walls-only
  texture it fed is now generated from `map/map_full_.png` at startup.
- **The phantom `siren_4` / `siren_5` loader entries** — those files were
  never shipped and the loader silently skipped them at every startup.
- **`name.png` out of the installed assets** — it is the README banner
  and moved to `.github/name.png`; the game never read it, so the
  installed copy was 11 KB of dead weight in every zip and installer.

### Fixed

- **CI zip guards updated for the new layout** — the packaging step still
  demanded the four per-ghost folders and 20 GIF files; it now checks the
  shared `enemy/` set, `Pac-Man-move.gif`, 18 SFX mp3s + `pause_beat.ogg`
  and the 6 GIF files the package actually contains.
- **README File structure** now lists the `Music/` folder (menu, slot and
  level-clear loops with their CREDITS.txt) that was missing from the tree.
- **The title screen still built the retired per-ghost paths** — it asked
  for `graphic/game/Blinky/Blinky (Right).gif` and friends, which no longer
  ship, so startup died in `GifAnimation::load` with
  `[Ghost] Cannot open`. It now loads the shared
  `enemy/enemy_side.gif`, mirrors it to face right and recolors the body
  per ghost — exactly what the in-game `Ghost` class already does.
- **The installer still called itself Word-Man 0.1.2** — `AppVersion`,
  `UninstallDisplayName` and `OutputBaseFilename` were hardcoded in
  `wordman.iss`, so a release shipped `Wordman_v0.1.3-windows-x64.zip`
  next to a `Wordman_v0.1.2-setup.exe`. The version now comes from
  `core/lib/header/version.h` (CI passes it to Inno Setup as
  `/DAppVersion=$VER`), one source for every artifact name; the bug-report
  version dropdown and SECURITY.md list 0.1.3 too.
- **The first size-pack build failed on GCC 16.2's LTO** — an internal
  compiler error in `lto1` (symtab.cc `binds_to_current_def_p`, triggered
  through `GifAnimation`) is a compiler bug, not a code bug, so `-flto`
  is dropped from the size pack until a GCC update; `-Os`, stripped
  symbols, dead-code elimination and `-fno-rtti` all stay. The five
  `sf::Texture::loadFromImage` calls that ignored their `[[nodiscard]]`
  result now check it and log — the build is warning-clean again.
- **The size report crashed on a PowerShell pitfall** — its folder-size
  helper was named `Cat`, but `cat` is a built-in PowerShell alias for
  `Get-Content`, aliases resolve before function definitions, and
  `Get-Content` refuses directories. Renamed to `SizeOf`. The first real
  CI run then read: raw exe **290 KB**, DLLs 30 files / **18.0 MB**
  (`libopenal-1.dll` 2.7 MB and `libstdc++-6.dll` 2.6 MB on top), assets
  ~1.2 MB — and UPX packed the exe to **131 KB** (the zip guard, still
  assuming a 250 KB floor, false-fired on that good news; it now expects
  100 KB+).
- **Double compression made the installer bigger, not smaller.** The
  first full run measured the zip 8.94 → 7.70 MB (UPX wins against its
  weak DEFLATE) but the setup 8.45 → 9.36 MB: Inno Setup's lzma2/max
  already compresses raw binaries better than UPX, so handing it
  pre-packed files only added UPX's decompression stubs. The packaging
  step now runs `upx -d` (byte-exact restore) after the zip is built,
  so the installer is compiled from the raw binaries again — back at
  its ~8.5 MB floor — while the zip keeps the packed files. The setup
  cannot go below ~8 MB no matter what: it must carry all 30 runtime
  DLLs (18.0 MB) and the 1.2 MB of assets; the 1 MB class size belongs
  to `Wordman.exe` itself (131 KB packed).
- **Three codec DLLs shipped but were never loaded.** The bundling step
  copied `libFLAC.dll`, the two `libvorbis` DLLs and `libogg.dll` for
  sfml-audio — correct for SFML 2, whose audio codecs lived in separate
  libraries, but SFML 3 embeds dr_mp3/dr_flac/stb_vorbis inside
  `libsfml-audio-3.dll`, so nothing in the package imports them
  (~1.3 MB raw). Removed from `build.bat` and CI; the recursive `ldd`
  fixpoint is the safety net — it re-copies anything the game actually
  imports, so the game cannot start with files missing. The size report
  now prints the full DLL list and UPX runs `--ultra-brute` for the
  last percent.
- **A maze wall stayed bright under every dimmed menu** (player report,
  confirmed with a screenshot): the exit dialog darkened everything
  except two bright blue wall segments at the maze's right edge. The dim
  layer was sized to the arcade's 224-pixel playfield, but this maze's
  right wall sits one column further — the map image is 228 wide with
  empty padding on the right — so that wall column slipped out of the
  dim. The dim now uses the real maze width parsed from the map image
  at startup, so menus darken the whole playfield whatever its size.
- **The exit/quit dialog now pauses the game behind it** (user request):
  the freeze used to come only from the pause menu that opens the
  dialog, so what happened behind a confirm depended on the path taken —
  a dialog over a live game left the run going (sirens howling, ghosts
  moving, a death possible while you were deciding). Opening "DO YOU
  WANT TO EXIT?", "RESTART THE GAME?" or "BACK TO THE MENU?" now
  freezes the simulation and the sound itself, and CANCEL resumes the
  run exactly where it was; the YES paths un-freeze the sound before
  restarting or leaving. No path can leave the game running behind a
  dialog any more.
- **The DLL layer lost ~5 MB of dead weight — the glib chain** (the
  size-reduction plan, step 1): MSYS2's freetype pulled libharfbuzz →
  libglib → libiconv / libpcre / libintl / libffi into every package,
  and a game rendering plain TTFs never loads any of it. CI now builds
  freetype from source (pinned VER-2-13-3) with every optional codec
  disabled — no harfbuzz, png, zlib, bzip2, brotli, zstd — and ships
  that minimal `libfreetype-6.dll` next to the exe. Windows resolves
  DLL imports from the application folder first, so libsfml-graphics
  binds to the minimal one and the fat chain never enters the bundle;
  the ldd fixpoint still guarantees nothing the game imports can go
  missing. A new CI guard FAILS the build if any glib-chain DLL
  reappears, and the zip check's DLL floor drops 10 → 7 to match the
  slim set (4 SFML + 3 GNU runtime + openal + minimal freetype).
  Expected net drop ~4-5 MB raw across zip and installer; exact
  numbers land in the CI size report.
  Not done this round, on purpose: static-linking libstdc++ does NOT
  shrink the bundle — the SFML and OpenAL DLLs import libstdc++-6.dll
  themselves, so it stays either way. It only grows the exe.
- **Round 2 — the guard caught the rolling repo in the act**: the next
  CI run re-bundled the whole fat chain anyway. Cause: MSYS2 is
  rolling, and its sfml package had moved to 3.1 between builds —
  system codec DLLs (libFLAC/libvorbis), harfbuzz text shaping (the
  whole glib chain) and a TLS-capable network module
  (mbedtls/libssh2/libcrypto) all became real imports again. The fix
  goes to the root: CI now clones SFML 3.0.2 (pinned) and builds it
  from source — no network module at all, audio codecs vendored inside
  libsfml-audio, graphics compiled against our minimal freetype — so
  the dependency tree is fixed by construction instead of by
  filtering. The MSYS2 sfml package is dropped from the install list;
  only openal comes from MSYS2. The ldd fixpoint now logs which DLL
  imported each addition, so any future regression names its culprit
  in the log, and the banned list grew to cover the codec, TLS and
  glib chains together.
- CI ordering bug (caught by the next run): the exe was compiled
  before the SFML/freetype source steps ran, so every
  `#include <SFML/...>` failed with "No such file or directory" — the
  old build found SFML headers implicitly in /ucrt64/include, but the
  source-built ones live in /tmp/sfml, which did not exist yet at
  compile time. A verify guard now pins the step order so it cannot
  silently flip back.
- CI fix, second half: the SFML source build compiled cleanly but the
  first DLL link died — GCC 16.2 left the std::string move constructor
  unresolved in the sfml-system shared link. The fix pinned the dynamic
  libstdc++ after the objects, but the route still died a second time
  (see next bullet).
- CI fix, third strike: the from-source SFML build died again (same
  `Error 2` tail), so the source-build route is retired. SFML is now
  installed from MSYS2's own packaged build of the same version
  (3.0.2), fetched from an immutable versioned archive URL with
  `pacman -U` — proven binaries that no repo drift can touch. Package
  evidence settled every bundle question: libsfml-graphics imports
  only libfreetype-6.dll (19 FT_* symbols, all ancient API — our
  minimal freetype covers them, so the in-house freetype step is back
  and the glib chain stays cut); the audio codecs
  (libFLAC/libogg/libvorbis) are real dependencies and ship via the
  import fixpoint; libjpeg and the network module are never imported;
  and openal is statically linked INSIDE libsfml-audio (WASAPI backend
  strings verified in the DLL) — no openal DLL ships at all. Expected
  bundle: 13 DLLs (4 SFML + 3 GNU runtime + minimal freetype + 5 codec
  DLLs), pinned except the runtime.
- CI fix, fourth run: the pinned-package pipeline finally BUILT clean —
  the bundle came out as exactly the 13 predicted DLLs — but the final
  required-DLL checklist still used the single anchored pattern from
  the in-house-build era, and `^sfml-graphics-` can never match the
  package's `libsfml-graphics-3.dll`. The check now accepts both
  spellings (bare or lib-prefixed), and the local CI simulation
  replays the required loop against lib-prefixed stand-ins so a
  checklist/naming mismatch can never reach GitHub again. The same
  sweep caught a local regression: build.bat had stopped copying the
  audio codec DLLs based on the wrong "codecs are vendored" claim —
  the MSYS2 package's libsfml-audio hard-imports
  libFLAC/libogg/libvorbis, so a locally built game would have
  refused to start. The copies are back.
- Size, fifth round: the import-table check (pefile) proved the
  13-DLL bundle is already minimal — libvorbisenc-2.dll is a hard
  import of the pinned libsfml-audio-3.dll and must ship, while
  libsfml-network is imported by nothing and stays banned. The only
  real bytes left were the three music tracks (962 KB, 82% of the
  game data). All three are CC0 with published sources, so they were
  re-encoded straight from those sources at Vorbis quality 0 instead
  of from the previous lossy files: 962 KB -> 640 KB and both
  artifacts shrink by the same ~315 KB, with the measured long-term
  spectrum error in the audible band matching the old files within
  0.02 dB. "8-Bit Victory Loop" is a mono Famitracker render (side
  energy -114 dB) and now ships as a 48 kbps mono file; "Stage
  Select" keeps stereo at 67 kbps (-12 dB side energy is real
  content) and the title screen keeps stereo at 52 kbps. Everything
  else measured at its floor: 18 SFX MP3s already 44.1 kHz mono at
  the codec floor (~78 KB), fonts unsubsetted to avoid missing
  glyphs (61 KB), graphics optimized in earlier rounds, exe packed
  with UPX --ultra-brute after -Os -s gc-sections, installer on its
  measured-optimal raw+lzma2 config, and the zip kept Explorer-native
  (a 7z would save ~150 KB but breaks casual users). The notch below
  quality 0 was measured too and comes out BIGGER (libvorbis spends
  more, not less, below quality 0), so q0 is the hard floor rather
  than a taste choice.

Deliberately not touched: the ghost GIFs keep their eye frames per
direction (up/down stay separate — the eyes look where he moves).
`Pac Man.png` (the life icon, with its 174 soft alpha levels) stays
pristine — palette packing would harden its edges. The eight pickup SVGs
stay separate: merging them into one sprite-sheet SVG measured 3 254
bytes against 3 817 bytes — a 563-byte gain that did not justify the
crop-rect code and its visual risk.

A note on honesty: the shipped Up/Down Pac-Man GIFs had his eye drawn per
direction, and a rotated sprite places that eye pixel differently. The
difference is a couple of pixels inside a 13x13 sprite, only visible
frame-by-frame — accepted in exchange for the single-file structure the
arcade itself used.

## [0.1.2] — 2026-12-14

Bug-fix release from a full pass over the C++ code, plus several new features.

### Fixed

- **Classic mode after a Word Finding game could never be cleared.** The
  "word mode requested" flag was never cleared when a game started, so the
  first Classic game after any Word Finding round silently ran as a broken
  Word Finding game — no letters on the maze, and the level could never
  finish because the win check looked at the wrong mode. The flag is now
  reset for every new game.
- **Pressing Enter on the mode-select screen ignored the highlighted
  button.** It always started Classic — even when WORD FINDING was
  highlighted, which started both flows at once. Enter now uses the
  highlighted button.
- **The slot machine could pick from an empty word pool** when the word
  list contained only duplicate copies of the previous word, which made the
  random picker read outside its range (undefined behavior / crash). The
  pool now keeps the previous word as a safe fallback instead.
- **The Word Finding penalty popup was dishonest.** Collecting a wrong
  letter with a score under 50 showed "-50" while the game actually took
  less. The popup now shows the real amount (and nothing is shown at a
  score of 0).
- **The ABOUT page never appeared.** The button existed, but the page was
  never built, so clicking ABOUT only dimmed the screen while every other
  button vanished. The page is now built at startup and renders like the
  INFO page; every link on it works.
- **RESET SCORES did not always reset what it said.** The wipe removed the
  two high-score files and zeroed the high-score counter, but the HUD's
  current score was left standing, and a later mode switch could reload a
  stale value when the file read came back empty. The reset now zeroes
  both HUD numbers instantly, and loading a missing file means "no high
  score" — a wipe is a wipe, every time.
- **The volume percentage sat on the SOUND button in the settings.** The
  slider drew its percent text right under the track, exactly where the
  next button starts. The text now sits beside the slider on its own
  row — in the settings and the pause menu alike.
- **The PAUSE and MUTE keys ignored the key binds.** Both keys were read
  from a hardcoded P and M instead of the player's bindings, so after
  rebinding them on the KEY BINDS screen the old keys kept working and
  the new ones did nothing. Both actions now go through the bindings
  (Esc is still reserved for menus and cannot be bound).

### Added

- **RESTART button in the pause menu.** Until now a mid-run restart meant
  pause → MENU → PLAY → choosing the mode again. The pause menu now has
  RESTART next to RESUME and MENU; mouse, keyboard and gamepad all work.
- **The window title shows the version** ("Word-Man v0.1.2"), in windowed
  mode and fullscreen.
- **ABOUT page on the title screen.** It opens from a small info icon
  beside the settings gear at the top of the screen, so the bottom row is
  back to PLAY / INFO / QUIT. The page shows SOURCE CODE, SOURCE ZIP (direct
  download of the source code), REPORT A BUG, NEW FEATURE and DEV PROFILE —
  each button opens the right GitHub page in the browser, BACK returns.
- **Auto-pause when the window loses focus.** Alt-Tab or clicking another
  window freezes the game exactly like a manual pause until the player
  resumes it.
- **Yes/No confirmation for destructive buttons.** RESET SCORES, RESTART,
  MENU (while a game is running), UNINSTALL and the window close button
  now open an "are you sure?" screen — CANCEL is highlighted first,
  Esc/gamepad-B cancels — so a stray click can no longer wipe the high
  scores or abandon a running game. After a game is already over, RESTART
  and MENU stay one-click, since nothing is lost.
- **UNINSTALL in the settings screen — but only when it makes sense.** If
  the game was set up with the installer, its uninstaller
  (`unins000.exe`) sits next to the exe, and settings shows an UNINSTALL
  button. A warning screen comes first (the game folder will be deleted
  and there is no way back; only the saves in `User_data` are kept),
  then the Yes/No question, and on YES the standard Windows uninstaller
  starts while the game closes. Portable zip copies show nothing.
- **KEY BINDS screen — in the settings and on the LEVEL CLEAR screen.**
  SETTINGS now has a KEY BINDS button that opens a rebind menu like any
  other game: ten actions (the four steering keys and their WASD
  alternates, PAUSE and MUTE) each show their current key — click one,
  press a key, done. A key can serve only one action: picking a key that
  is already in use is refused with a red note. Every customized action
  carries a small reset arrow that puts just that key back, RESET
  DEFAULTS asks Yes/No before restoring arrows / WASD / P / M at once,
  and the LEVEL CLEAR menu got the same KEY BINDS button so the keys can
  also be changed mid-game. The choices are saved to
  `main/Data/User_data/keys.txt` so they survive a restart; the steering
  follows the bindings in game, Esc stays reserved for the menus (it
  cannot be bound), and fullscreen stays on F11 / Alt+Enter.
- **Icons on the menu buttons.** Every text button now carries a small
  pixel-art glyph in the same style as the settings gear — play triangles
  on PLAY / RESUME / NEXT, the exit symbol on QUIT, an arrow on BACK, a
  house on MENU, a speaker on the sound toggle, corners on FULLSCREEN, a
  circular arrow on RESTART / RESET SCORES, a letter A on WORD FINDING,
  angle brackets / download / bug / plus / person on the ABOUT links, a
  trash bin on UNINSTALL, and a check or cross on the Yes/No screen.
  Buttons got a few pixels wider so text and icon never collide.
- **Background music.** The menus used to be quiet — now the title screen
  (and everything on it), the Word Finding slot machine and the LEVEL
  CLEAR screen each loop their own chiptune track, while actual gameplay
  keeps the arcade sirens. The three tracks are CC0 (public domain) works
  from OpenGameArt — by Joth, SubspaceAudio (Juhani Junkala) and Wolfgang_
  — credited with their source links in `main/assets/audio/Music/CREDITS.txt`.
  They were re-encoded to OGG Vorbis with the silence trimmed so they loop
  tightly, play at 60% of the sound volume so the effects stay on top, and
  the game runs fine when the folder is missing.
- **UI sound effects.** Until now only the arcade events made noise — every
  menu was silent, a button press gave no feedback at all. Every button
  now answers with a short click; BACK / CANCEL, and Esc or gamepad-B
  closing a screen, play a falling tone; YES on a confirmation chimes;
  and a refusal buzzes: a rebind key that is already in use, a wrong
  letter in Word Finding, PLAY WORD while the reels still spin. Moving
  the menu highlight and each volume step (keys, gamepad, mouse wheel)
  tick quietly, F11 / Alt+Enter answers like the FULLSCREEN button, a
  captured rebind key clicks home, and canceling a rebind falls back.
  The five sounds are tiny generated WAVs
  (`main/assets/audio/SFX/ui_*.wav`) and follow the same volume and mute
  settings as the game itself.

### Changed

- **The big DOWNLOAD button on the README now points at the installer**
  (`Wordman_v0.1.2-setup.exe`) instead of the zip; the zip stays in the
  download table below.
- **Contributor forms.** The repository ships Bug report and Feature
  request issue templates plus a contact config, and CONTRIBUTING.md links
  them — anyone can report a bug or suggest a feature cleanly without
  knowing the project's conventions.
- **Only the current release note is kept in the repository** (`Gitmd/`).
  Older notes live in their GitHub Releases, where people actually
  download them.
- **No volume bar on the settings screen.** Scrolling the wheel or pressing
  the volume keys there now just moves the slider that is already on
  screen, instead of also flashing the HUD volume indicator — the same
  behavior as the pause menu. While a Yes/No confirm is open, Esc only
  cancels the dialog; it no longer also unpauses the game.
- **The ghost AI now plays by the original arcade rules.** The four
  personalities (Blinky chases your tile, Pinky aims four tiles ahead,
  Inky doubles the vector through Blinky, Clyde chickens out within eight
  tiles), the scatter/chase schedule, house exit counters and frightened
  randomness already matched the arcade — but Cruise Elroy, Blinky's
  end-game speed-up, did not: from level 5 he ran at up to 105% of full
  speed while Pac-Man tops out at 100%, and he kept that speed
  immediately after you lost a life, which made late levels effectively
  unwinnable. He now tops out at 100% — matching you, never passing you —
  drops back to ghost speed at level 21+ (where even Pac-Man slows down),
  and is on hold right after a death until you eat the first dot, exactly
  like the original. The Elroy dot thresholds now follow the arcade table
  as well (50/60/60/60 for levels 9-12, not 60/60/60/80).

## [0.1.1] — 2026-12-14

Fix release for the first CI-built Windows package.

### Fixed

- **The game no longer starts with files missing.** The CI package now ships
  every runtime DLL: after the build, the workflow walks the full dependency
  chain of the exe (with `ldd`) and copies each required DLL from MSYS2 —
  SFML, OpenAL, freetype and their own dependencies (libpng, zlib, brotli,
  …) — until nothing is left, and it fails the build if a core DLL is
  missing.
- **The package now has the folder layout the exe expects.** The 0.1.0 zip
  copied the assets one level too high (`Wordman/assets/…` instead of
  `Wordman/main/assets/…`), so even the full zip started with the error popup
  listing many missing files. The exe loads `main/…` relative to its own
  folder, so CI now copies the whole `main/` tree next to `Wordman.exe`,
  checks the copied files immediately, and verifies the extracted zip against
  the exact paths the game loads (word list, fonts, graphics, SFX, GIFs).
- **The error popup now lists every missing file by name.** The game used to
  stop at the first failed texture (for example only `map.png`), hiding the
  rest of the story. A new preflight pass runs before loading and checks all
  51 game files — the word list, all fonts, the map graphics, every pickup
  SVG, every ghost and Pac-Man animation, every sound — and prints each
  missing one into `error.log` and the error popup, so the report says
  exactly what is absent and from where.
- **Incomplete packages can no longer be published.** The workflow extracts
  the finished zip inside CI and verifies the exe, every DLL, the word list,
  the fonts, all ghost folders, all 8 fruit SVGs, the map graphics, the SFX
  set and the GIF animations — and now also compares every file under
  `main/` in the zip against the repository, file by file, so no asset can
  be silently lost in packaging.
- Download links in the README and the release notes now use the real
  release tag format (`0.1.0`, `0.1.1` — without a `v` prefix), matching the
  tags created on GitHub.
- Fixed the CI sanity check itself: it searched for `sfml-graphics*.dll`,
  but MSYS2 names the SFML libraries `libsfml-*-3.dll` (with the `lib`
  prefix). The check failed right after all DLLs had been collected
  correctly; it now greps the bundled list for the real names, including the
  recursive dependencies the collection added (libpng, zlib, brotli,
  harfbuzz, mbedtls, …).
- Renamed two ghost animations whose file names had a typo:
  `Blinky (RIght).gif` and `Inky (RIght).gif` are now `… (Right).gif`,
  matching what the code loads. The game only ever found them because
  Windows ignores letter case; on case-sensitive systems they counted as
  missing.
- **The game finds its files no matter how it is started.** Windows starts an
  exe in whatever folder it was launched from — a shortcut's "Start in" field
  or a terminal can point somewhere else, and then the game sees no assets
  at all. The game now switches to its own exe folder on start, so assets,
  saves and `error.log` are always found next to it. If the data folder is
  still genuinely absent, the error popup says exactly that (and how to fix
  it) before listing the missing files.

### Changed

- The release zip now extracts into a `Wordman/` folder: unzip it, open the
  folder and run `Wordman.exe`.
- **A real Windows installer now ships with the release.** CI compiles
  `Wordman_v0.1.1-setup.exe` with Inno Setup from the exact files that go
  into the zip. It is a standard wizard: license page, install-folder
  choice, a desktop-shortcut checkbox and "launch Word-Man" on the finish
  page. Word-Man appears in "Apps & features" with a proper uninstaller;
  files the game creates later (saves in `main\Data\User_data\`) are not
  touched by uninstalling. The portable zip stays exactly as it was, and
  the bare startup exe is replaced by the installer.

## [0.1.0] — 2026-12-13

First release of this repository: Word-Man, the Pac-Man game with a mix of
word-finding, made with C++17 and SFML 3.

### Added

- **Classic mode** — the full maze: dots, power pellets, fruit bonuses,
  scatter/chase ghost AI (Blinky, Pinky, Inky, Clyde), siren speed-up,
  level progression and the level-clear flash.
- **Word Finding mode** — eating dots reveals letters; the slot machine picks
  the target word from `main/Data/word.txt`; find every letter to win the word.
- **Ghost AI per personality** — Blinky chases directly (speeds up near the
  end), Pinky aims 4 tiles ahead, Inky flanks using Blinky's position, Clyde
  chases when far and retreats when close.
- **Fruit pickups** — cherry, strawberry, orange, apple, melon, galaxian, bell
  and key (SVG, rasterized with nanosvg), with a level fruit indicator.
- **Title screen, menus and HUD** — WORD-MAN logo, character list, mode
  select, pause, death, win and info screens; 1UP/HIGH SCORE, READY! and
  GAME OVER, life icons.
- **Settings** — volume popup with slider, mute, and fullscreen choice; saved
  between sessions in `main/Data/User_data/`.
- **High scores** — kept per mode, resettable from the menu.
- **Quality-of-life** — resizable window with letterboxed 800×600 view,
  window icon, embedded exe icon, hidden console with a popup when the game
  stops due to an error, and a crash log in `error.log`.
- **Build tooling** — `build.bat` for MSYS2 UCRT64 (g++, icon embedding, asset
  sync, DLL copy) and a GitHub Actions workflow that builds Windows releases
  automatically.

### Notes

- The version counter restarts at 0.1.0 with this repository; it is unrelated
  to earlier builds of the project.
- The code is licensed under the MIT License; third-party assets keep their
  own licenses (see README → License).

[0.1.1]: https://github.com/L-Malakar/Wordman/releases/tag/0.1.1
[0.1.0]: https://github.com/L-Malakar/Wordman/releases/tag/0.1.0
