# Contributing to Word-Man

First of all, thank you for wanting to help! Word-Man is a small, fun project —
the classic maze game with a word-finding mode, the PAC-SNAKE hybrid
(Pac-Man whose trail turns solid Snake-style), unlockable skins and a
built-in GitHub update checker — and every kind of contribution is welcome:
code, bug reports, ideas, documentation and asset improvements.

By participating in this project you agree to follow the
[Code of Conduct](CODE_OF_CONDUCT.md).

## 1. Ways to contribute

- **Bug reports** — something crashes or looks wrong? Open
  [a bug report](https://github.com/L-Malakar/Wordman/issues/new?template=bug_report.yml)
  and fill in the form: game version, where it happened, what happened and the
  exact steps — plus `error.log` from the game folder if one was created.
- **Feature ideas** — open
  [a feature request](https://github.com/L-Malakar/Wordman/issues/new?template=feature_request.yml)
  and describe the feature, how a player would use it, and why it would make
  the game better.
- **Code** — pick an open issue or improve something you care about, then send
  a pull request (see the rules below).
- **Words** — `main/Data/word.txt` holds the word list (5–10 letters, sorted by
  length). Good word additions are a great low-effort contribution.
- **Documentation** — fixing a typo or clarifying a section of this README
  counts, too.

## 2. Development setup (Windows)

Word-Man targets Windows and is built with MSYS2 (UCRT64) + g++.

1. Install [MSYS2](https://www.msys2.org/) at `C:\msys64` (the default path
   the build script expects).
2. In the **UCRT64** shell, install the compiler and SFML:

   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sfml
   ```

3. From the repository root, run:

   ```bat
   build.bat
   ```

   The script compiles the game into `Wordman\Wordman.exe`, copies the assets,
   DLLs and Data next to it, and offers to launch the game. Set
   `SHOW_CONSOLE=1` at the top of `build.bat` if you want to see error
   messages while debugging.

The game uses the **SFML 3 API** and C++17.

## 3. Project layout

```
core/src/engine/PacmanMain.cpp   # main(): game loop, states, input
core/lib/header/                 # headers (one per system + third-party)
core/lib/cpp/                    # system implementations (+ enemy/ subfolder)
main/assets/                     # graphics, fonts, audio (loaded at runtime)
main/Data/                       # word list + User_data/ (created at runtime)
```

Keep new systems in this pattern: a header in `core/lib/header/`, an
implementation in `core/lib/cpp/`, loaded from `PacmanMain.cpp`.

## 4. Pull request rules

- One topic per pull request; keep the diff focused.
- Write code that reads like the surrounding code: same naming style
  (`camelCase` functions and variables, `PascalCase` types), same comment
  density, plain C++17 without extra dependencies.
- Test your build before pushing: the game must start, run a full round of
  all three modes (Classic, Word Finding and PAC-SNAKE) without errors, and
  `build.bat` must finish with 0 errors.
- Do **not** commit build output (`Wordman/`), DLLs, `.exe` files, save files
  or `error.log` — they are already ignored by `.gitignore`.
- Do **not** re-format or reorganize files unrelated to your change.
- Write clear commit messages in the imperative: `"Fix ghost speed on level 3"`.

## 5. Asset contributions

Graphics, fonts and sounds live under `main/assets/`. If you replace or add
assets, keep the exact file names and paths the code loads (see the README's
file structure section), and only submit assets you have the right to share.
Note the license situation: the code is MIT, but third-party assets keep their
own licenses (see the README's License section).

## 6. Licensing

By contributing, you agree that your contributions are licensed under the
[MIT License](LICENSE) together with the rest of the project.
