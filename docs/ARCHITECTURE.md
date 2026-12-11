# Ani-Desk Architecture

Status: Phase 1 design. Verified against ani-cli `5.2.3`, upstream commit `bca7647bbc730d1a5ca450dd5b44c3bf20f21070` (master, fetched 2026-12-11).

## Brief vs. current ani-cli

- Source site is now miruro (`miruro_curl`, `miruro_search`, `miruro_episodes`, `miruro_media`, ani-cli:152-265). Brief names no site, so no contradiction. Ani-Desk never touches it.
- curl lookup prefers curl-impersonate builds (`curl_firefox135`, `curl_chrome136`, ...) before plain `curl` (ani-cli:495). Plain `curl` still satisfies it.
- `patch` needed only for `-U` self-update (ani-cli:592). Ani-Desk never calls `-U`.
- Player search on Linux also accepts Flatpak mpv (`io.mpv.Mpv`) and `vlc` (ani-cli:507). Relevant for SteamOS.

## Stack

Choice: C++20 + Qt 6 (Qt Quick / QML UI, Qt Network, QProcess). Single native binary `Ani-Desk`. External mpv launched by ani-cli, observed over mpv JSON IPC. Changed from the Python/PySide6 draft on 2026-12-11 at the user's request for a fast compiled language. C++ ↔ QML interface: `docs/CONTRACT.md`.

| Concern | Why this stack |
|---|---|
| Distro coverage | Qt 6 ships in every target repo: Arch `qt6-declarative`, Debian 13/Ubuntu 24.04+ `qml6-module-*`, Fedora `qt6-qtdeclarative`, openSUSE `qt6-declarative` [unverified names outside Arch/Debian]. Flatpak: `org.kde.Platform` runtime. AppImage: bundled via linuxdeploy-plugin-qt. |
| mpv integration | ani-cli starts the player itself (ani-cli:402-450). Embedding libmpv would need stream URLs from ani-cli = reimplementing it (hard rule 1). External mpv; `--input-ipc-server` injected via `ANI_CLI_PLAYER_FLAGS` (ani-cli:510), `QLocalSocket` reads `time-pos`/`duration` for continue-watching; resume via `--start=`. |
| Wrapping a shell script | `QProcess` with env, timeouts, stderr capture. A pty slave on stdin, because ani-cli switches the menu to rofi/dmenu when stdin is not a tty (ani-cli:518-521). |
| Gamepad | No extra library: read Linux joystick API `/dev/input/js*` (`linux/joystick.h`, kernel header) → synthesized key events. Steam Deck Gaming Mode: Steam Input also maps to keys. |
| Packaging / immutable OS | One binary + QML compiled into resources. Native packages are trivial; Flatpak/AppImage cover SteamOS without touching `/`. |

Rejected:
- Python + PySide6: slower startup, first draft, replaced at user request.
- Rust + Slint/egui: no QML-grade animation/focus model, smaller packaging footprint in distro repos.
- Tauri / Electron: WebKitGTK drift / 150 MB runtime, two languages.
- GTK4 (C or Rust): poster-row animations and gamepad focus harder than QML.
- Flutter Linux: weak gamepad story, no distro packages.
- Embedded libmpv (any stack): needs stream URLs → reimplements ani-cli.

## Project tree

```
Ani-Desk/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── backend/    ProcessRunner (pty + process group), AniCliBackend, MpvIpcWatcher, menu-capture.sh
│   ├── metadata/   AniListClient, AniListQueries, ArtworkResolver, EpisodeMetadata
│   ├── storage/    Storage (atomic JSON), LibraryStore
│   ├── system/     DependencyChecker, OsRelease
│   ├── input/      GamepadInput (linux/joystick.h)
│   └── ui/         LibraryController, HomeCatalog, ImageCacheProvider
├── qml/            UI (Main, Theme, HomePage, HeroBanner, PosterRow, PosterCard, SearchPage, MyListPage, DetailPage, EpisodeGrid, DependencyPage, ErrorPanel, FocusFrame)
├── data/Ani-Desk.desktop
├── packaging/arch/PKGBUILD
├── packaging/debian/build-deb.sh
├── packaging/{rpm,appimage,flatpak}/   later milestones
└── docs/ (ARCHITECTURE.md, CONTRACT.md, PLATFORMS.md)
```

Logo: text wordmark rendered by QML `Text`; desktop icon uses the theme icon `video-display` until a human-made logo exists.

## Artwork (AniList)

- `POST https://graphql.anilist.co`, query `Media(search: $title, type: ANIME)` → `id`, `idMal`, `title`, `description`, `coverImage { extraLarge }`, `bannerImage`, `episodes`.
- Title from ani-cli search line → AniList search; first hit cached in `anilist_matches.json`.
- Images downloaded byte-for-byte, stored at native format/resolution. Missing image → plain text title card.
- Rate limit 90 req/min [unverified current value]; queue + on-disk cache.

## Local storage (XDG)

| Data | Path |
|---|---|
| settings.json | `$XDG_CONFIG_HOME/ani-desk/` (default `~/.config/ani-desk/`) |
| favorites.json, watch_history.json, continue_watching.json, anilist_matches.json | `$XDG_DATA_HOME/ani-desk/` (default `~/.local/share/ani-desk/`) |
| ani-cli history (`ANI_CLI_HIST_DIR`) | `$XDG_STATE_HOME/ani-desk/ani-cli/` |
| image cache | `$XDG_CACHE_HOME/ani-desk/images/<sha256(url)>.<ext>`, https only, trimmed to 384 MiB when over 512 MiB at startup |
| backend logs (raw stderr) | `$XDG_STATE_HOME/ani-desk/logs/` |
| mpv IPC socket | `$XDG_RUNTIME_DIR/ani-desk/mpv-<pid>.sock` (Windows: named pipe `\\.\pipe\ani-desk-mpv-<pid>-<seq>`) |

JSON files written atomically (temp file + `os.replace`). Flatpak maps XDG vars into `~/.var/app/<id>/`.

## Windows

Status: built by CI only (`.github/workflows/build.yml`, `windows-latest`, Qt 6.8 MSVC 2022 x64). Not run on a real Windows machine yet. See `docs/PLATFORMS.md`.

### Runtime requirements

- Git for Windows (`winget install Git.Git`). Provides `bash.exe`, `grep`, `sed`, `tput` used by ani-cli.
- ani-cli script. Either on `PATH` as an extensionless `ani-cli` file, or scoop: `scoop bucket add extras`, `scoop install ani-cli` (`%USERPROFILE%\scoop\shims\ani-cli` or `apps\ani-cli\current\ani-cli`).
- mpv on `PATH` (`scoop install mpv`). ani-cli starts `mpv.exe`.
- curl.exe (ships with Windows 10 1803+).
- Optional: yt-dlp, ffmpeg.

### Launch decisions

- Bash lookup (`DependencyChecker::findBash`): first `bash.exe` on `PATH` excluding `%SystemRoot%\System32` (that is WSL), then `%ProgramFiles%\Git\bin\bash.exe`, `%ProgramFiles(x86)%\Git\bin\bash.exe`, then `bin\bash.exe` next to the `git.exe` found on `PATH` (`...\Git\cmd\git.exe` → `...\Git\bin\bash.exe`).
- ani-cli runs as `bash.exe <ani-cli> <args>`. Qt paths already use `/`, which Git Bash accepts as-is.
- No pty on Windows. The only terminal test in ani-cli is `[ ! -t 0 ]` (`ani-cli:510`), which just forces `dmenu`/`rofi` when they exist. Neither is normally installed on Windows, so the test has no effect. ProcessRunner closes stdin right after start (`closeWriteChannel`), so ani-cli sees EOF instead of a hanging pipe.
- Process kill: `taskkill /T /F /PID <pid>` (kills the bash → mpv tree), then `QProcess::kill()`. POSIX keeps `kill(-pid, SIGKILL)` on the pty session.
- Menu capture: `ANI_CLI_MENU` = `bash.exe`, `ANI_CLI_MENU_FLAGS` = `menu-capture.sh`. ani-cli then runs `bash menu-capture.sh "<prompt>"` (`menu()` `*)` branch, `ani-cli:14`). The ani-cli process runs with the app directory as working directory, so the flag is a relative name with no spaces. `$3` is word-split and the install path may contain spaces. The script is copied with LF line endings at configure time, because a CRLF checkout breaks bash.
- mpv IPC: `--input-ipc-server=\\.\pipe\ani-desk-mpv-<pid>-<seq>`. Bash does not re-parse backslashes in an unquoted `$ANI_CLI_PLAYER_FLAGS` expansion, so the name arrives intact. `QLocalSocket` takes the bare name `ani-desk-mpv-<pid>-<seq>`. The pipe does not exist as a file, so readiness is a short `QLocalSocket` connect probe (20 ms) instead of `QFile::exists`. The full form is the one the mpv manual shows for Windows (`--input-ipc-server=\\.\pipe\mpvsocket`).
- History: `ANI_CLI_HIST_DIR` = `%LOCALAPPDATA%\ani-desk\ani-cli`. Runtime captures go to the temp dir. Settings and data use QStandardPaths (`%APPDATA%`, `%LOCALAPPDATA%`).
- Gamepad input is a no-op on Windows (Linux `/dev/input/js*` only). Keyboard and mouse work.
- Deploy: `qt_generate_deploy_qml_app_script` runs `windeployqt` at `cmake --install` time, so the staged folder has Qt DLLs and QML.

## ani-cli wrapper layer

Source: ani-cli 5.2.3, upstream bca7647bbc730d1a5ca450dd5b44c3bf20f21070, 717 lines. All `ani-cli:N` refs are line numbers in that file. Everything here is from static reading only. Nothing was executed. Items marked [unverified] need a runtime check.

Ani-Desk never reimplements scraping. It calls the `ani-cli` script as a subprocess and parses its stdout, stderr, exit code, and the history file.

### 1. Flags and environment

#### 1.1 CLI flags (parse block `ani-cli:531-599`)

Env defaults are read first (`ani-cli:488-529`), then the parser runs. Flags therefore override env values.

| Flag | Lines | Effect |
|---|---|---|
| `-v`, `--vlc` | 533-540 | Player = vlc variant per OS (`android_vlc`, `vlc.exe`, `iSH`, `vlc`). Overrides `ANI_CLI_PLAYER`. |
| `-s`, `--syncplay` | 541-550 | Player = syncplay (Darwin app path, Msys path, else `syncplay`). |
| `-q`, `--quality VAL` | 551-555 | Quality label. Missing arg → `die "missing argument!"` (552). |
| `-S`, `--select-nth N` | 556-560 | Preset 1-based anime index. Used at `ani-cli:661-663` (search) and `:629-630` (history). Not validated here. |
| `-c`, `--continue` | 561 | `source=history`. |
| `-d`, `--download` | 562-564 | `player_function=download`. Overrides `ANI_CLI_PLAYER`. Needs ffmpeg (`:612`). |
| `-D`, `--delete` | 565-568 | Truncates history file, `exit 0`. Destructive. |
| `-l`, `--logview` | 569-576 | `journalctl -t ani-cli` (Linux) or `log show` (Darwin), then `exit 0`. |
| `-V`, `--version` | 577 | `version_info` prints `5.2.3` (`:103-106`), exit 0. |
| `-h`, `--help` | 578 | `help_info` (`:46-101`), exit 0. |
| `-e`, `--episode`, `-r`, `--range VAL` | 579-583 | `ep_no=VAL`. Missing arg → die (580). Syntax in section 2.4. |
| `--dub` | 584 | `mode=dub`. |
| `--no-detach` | 585 | `no_detach=1`. mpv runs in foreground (`:421`). |
| `--exit-after-play` | 586 | `exit_after_play=1` and `no_detach=1`. |
| `--rofi` | 587 | `menu_program=rofi`. |
| `--dmenu` | 588 | `menu_program=dmenu`. |
| `--skip` | 589 | `skip_intro=1`. Requires `ani-skip` on PATH (`:607`). |
| `-N`, `--nextep-countdown` | 590 | `source=nextep`. `time_until_next_ep` (`:297-335`) prints and `exit 0` (`:334`). Contacts animeschedule.net (`:298`). |
| `-U`, `--update [branch]` | 591-595 | Patches its own `$0` via `update_script` (`:110-127`). Never call from GUI. |
| anything else | 596 | Appended to query, spaces → `+`. Unknown flags become query text. |

#### 1.2 Environment variables (`ani-cli:488-529`)

| Variable | Line | Default | Meaning |
|---|---|---|---|
| `ANI_CLI_MODE` | 488 | `sub` | `sub` or `dub`. Only `dub` changes behavior (`:218`). |
| `ANI_CLI_DOWNLOAD_DIR` | 489 | `.` | Download target (`:382`, `:381` `-P`). |
| `ANI_CLI_TMP_DIR` | 490 | `.` | Temp for subtitles `.vtt` (`:375`) and yt-dlp temp (`:381`). |
| `ANI_CLI_LOG` | 491 | `1` | `logger -t ani-cli` to syslog at play (`:403`). Set `0` for probes. |
| `ANI_CLI_QUALITY` | 492 | `best` | Default quality (`:287`, `select_quality` `:267-282`). |
| `ANI_CLI_EXACT` | 493 | `0` | `1` = exact title match on search (`:653-660`). No CLI flag. |
| `ANI_CLI_PLAYER` | 499, 501, 502, 504, 507 | per OS (mpv, then flatpak mpv, then vlc on Linux) | Player binary or name. Special value `debug` (`:413`, `:611`) prints links and does not play. |
| `ANI_CLI_PLAYER_FLAGS` | 510 | empty | Extra player flags, word-split. |
| `ANI_CLI_NO_DETACH` | 511 | `0` | `1` = foreground mpv. Same as `--no-detach`. |
| `ANI_CLI_EXIT_AFTER_PLAY` | 512 | `0` | Same as `--exit-after-play`. |
| `ANI_CLI_SKIP_INTRO` | 513 | `0` | Same as `--skip`. |
| `ANI_CLI_MENU` | 514 | `fzf` | Menu program. Any other name is called as `"$menu_program" $3 "$1"` (`:14`). |
| `ANI_CLI_MENU_FLAGS` | 515 | empty | Extra menu args, word-split (`:26`, `:642`, `:689`). |
| `ANI_CLI_HIST_DIR` | 523 | `${XDG_STATE_HOME:-$HOME/.local/state}/ani-cli` | History dir. File is `ani-hsts` (`:525`). Set to an app dir. |
| `ANI_CLI_DEFAULT_SOURCE` | 528 | `search` | `search`, `history` (`:623`), or `nextep` (`:646`). |
| `ANI_CLI_BRANCH` | 529 | `master` | Update branch only. |

Also read: `HOME` (`:523`), `XDG_STATE_HOME` (`:523`), `PATH` (`:545`, `:519-520`).

### 2. Non-interactive invocation

#### 2.1 `menu()` and `nth()`

`menu()` (`ani-cli:9-16`) dispatches on `$menu_program`. For a custom name the `*)` branch (`:14`) runs `"$menu_program" $3 "$1"`. `$3` is extra flags, `$1` is the prompt, and the list arrives on stdin.

`nth()` (`:19-35`):
- Empty stdin → return 1 (`:20-21`).
- Exactly one input line → no menu. Prints fields 2,3 and returns 0 (`:22-23`). This applies to anime and episodes alike.
- Otherwise the menu receives `cut -f 1,3 | tr '\t' ' '` (`:26`). The miruro id is stripped here. Only `N title` (or bare episode numbers) reach the menu.
- The first field of the chosen line is matched back into the input (`:31`). Returns `id\ttitle` for anime, or the episode line for episodes.
- Multi-select (`$2` = `-m` for fzf, `:601`) uses a sed range between first and last choice (`:33`).

Presets bypass `nth()` entirely:
- Anime: `-S N` sets `index`. `:661` takes line N directly and `:662` (menu) is skipped. If N is non-numeric, `:661` fails silently and `:663` dies "Invalid anime selection".
- Episodes: `-e` sets `ep_no`. `:668` is gated by `[ -z "$ep_no" ]`, so no episode menu.

Menu call sites:
- Anime pick: `:662`. Only without `-S`, and only if more than one result.
- Episode pick: `:668` (search) and `:687` (`select` in the loop). Only without `-e`.
- Playback loop: `:682`. Runs after every play unless `exit_after_play` exits at `:423`, or the player is `download` or `debug` (`:680`). Prompt is `Playing episode N of TITLE... `.
- Quality change: `:689`.

With a single anime result there is no anime menu. Execution continues to episodes. With a single episode, `nth` returns it and playback starts without a menu.

#### 2.2 Menu capture trick (list without playing)

ani-cli has no list-only mode. The menu program is the only place the list is printed, so a fake menu that saves stdin and fails captures it. Verified statically:
- `:14` passes stdin straight through.
- `:26` pipes the list in.
- Returning empty output makes `nth` return 1 (`:29`). The caller dies at `:663` or `:669` with exit 1.

Caveats:
- Titles arrive as `N title` (`:26`). The miruro id is absent, so the GUI addresses results by index with `-S`.
- Single-result search skips the anime menu (`:23`). The title is then printed nowhere. Use the query text, or the menu prompt text in the playback loop, as a fallback. [unverified]
- The menu is only used if `menu_program` is the custom name. See 2.3 for when it is overridden.

Capture script, at `$APP/bin/ani-desk-menu-capture`:

```sh
#!/bin/sh
for ani_prompt; do :; done
case "$ani_prompt" in
    "Select anime: "*) cat >"$ANI_DESK_CAPTURE_DIR/anime.txt" ;;
    "Select episode: "*) cat >"$ANI_DESK_CAPTURE_DIR/episodes.txt" ;;
    *) cat >/dev/null ;;
esac
exit 1
```

Prompts at `:662` (`Select anime: `), `:668` and `:687` (`Select episode: `).

#### 2.3 Terminal requirement (critical)

`ani-cli:518-521`: if stdin is not a terminal (`! -t 0`), `menu_program` is forced to `dmenu` if installed, then to `rofi` if installed. This overrides `ANI_CLI_MENU`. A GUI subprocess with a pipe or `/dev/null` stdin therefore ignores the capture script whenever rofi or dmenu exists.

Fix: spawn ani-cli with stdin on a pty slave (`os.openpty()`). Verified statically. Runtime behavior [unverified]. Windows has no pty; see the Windows section.

The capture approach also needs `ANI_CLI_MENU` to pass `dep_ch` at `:608` (`command -v` on an absolute path). Works if the script is executable.

#### 2.4 Commands

Common probe env (never writes into the real history):
```
ANI_CLI_PLAYER=debug ANI_CLI_LOG=0 ANI_CLI_HIST_DIR=$APP/probe-hist ANI_CLI_MENU=$APP/bin/ani-desk-menu-capture ANI_DESK_CAPTURE_DIR=$APP/capture
```

`ANI_CLI_PLAYER=debug` skips player checks (`:611`) and never launches a player. Playback still writes history (`:449`), so probes need their own `ANI_CLI_HIST_DIR`.

Search, list of titles:
```
ani-cli "one piece"
```
Read `$APP/capture/anime.txt` (lines `N Title`). Exit 1 with "Invalid anime selection" is expected. Missing file with a successful episode capture means one result.

Episode list for anime index 2:
```
ani-cli -S 2 "one piece"
```
Read `$APP/capture/episodes.txt` (one episode number per line, numeric sorted, `:195`). Exit 1 with "Invalid episode selection" is expected. If the show has exactly one episode, `nth` skips the menu (`:23`) and the debug player runs. Harmless, but writes history.

Play, dub, 1080p, one episode, exit tracking:
```
ANI_CLI_PLAYER=mpv ANI_CLI_PLAYER_FLAGS="--fullscreen" ANI_CLI_HIST_DIR=$APP/hist ANI_CLI_MENU=$APP/bin/ani-desk-menu-capture ANI_DESK_CAPTURE_DIR=$APP/capture ani-cli --dub -q 1080p --exit-after-play -S 2 -e 5 "one piece"
```
`--exit-after-play` sets `no_detach=1` (`:586`). With no range, `ani-cli` exits with mpv's exit code (`:423`). Only the mpv branch (`:418-424`) propagates the code.

Play, episode range:
```
ani-cli --dub -q 1080p --exit-after-play -S 2 -e 5-6 "one piece"
```
Exit happens after the last episode (`:423` checks `_range`, which is unset on the last iteration at `:471`).

Links only, no playback (for debugging or custom players):
```
ANI_CLI_PLAYER=debug ANI_CLI_HIST_DIR=$APP/probe-hist ANI_CLI_MENU=$APP/bin/ani-desk-menu-capture ani-cli -S 2 -e 5 "one piece"
```
Stdout (`:413`) prints `All links:` then one line per stream, then `Selected link:`, `Audio:`, `Subtitles:`. Stream line format (`:254-255`): `QUALITY SERVER URL|REFERER|ORIGIN|HLS|AUDIO|SUB`. The `>` separates quality/url in `links` (`:249`, `:281`).

Download to dir:
```
ANI_CLI_DOWNLOAD_DIR=$DOWNLOADS ANI_CLI_TMP_DIR=$APP/tmp ANI_CLI_HIST_DIR=$APP/hist ANI_CLI_MENU=$APP/bin/ani-desk-menu-capture ANI_DESK_CAPTURE_DIR=$APP/capture ani-cli -d --dub -q 720p -S 2 -e 5-6 "one piece"
```
Output file is `$DOWNLOADS/<sanitized "Title Episode N">.mp4` (`:374`, `:382`, `:387`). Subtitles, when present, are muxed in and the `.vtt` is kept (`:386-387`). yt-dlp is used if present and no separate audio track (`:381`). Download runs in foreground. It also writes history (`:449`).

Skip intro:
```
ANI_CLI_SKIP_INTRO=1 ani-cli --skip -S 2 -e 5 "one piece"
```
`ani-skip -i MAL -e EP` output is captured with no status check (`:405`). Skip flags are passed only to the mpv, flatpak, and yncpla branches (`:416`, `:419`, `:421`, `:438`). Other players ignore them.

History dir redirect:
```
ANI_CLI_HIST_DIR=$APP/hist ani-cli -c
```
History file becomes `$APP/hist/ani-hsts` (`:523-525`).

Continue from history:
```
ANI_CLI_HIST_DIR=$APP/hist ANI_CLI_DEFAULT_SOURCE=history ani-cli -S 1 -e 6
```
Uses `process_hist_entry` (`:339-353`). Each entry runs in background (`:626`). The list may be in nondeterministic order [unverified].

Notes on `-e` syntax (`:454-466`):
- `-e 5-6` and `-e "5 6"` both become a sed range from episode 5 to episode 6 in `ep_list`. `-e "1 3"` plays 1 through 3, not 1 and 3.
- `-e -1` is the last episode (`:456`).
- `-e 0` is broken. `:457` unsets `_start` before `:458` checks for `0`, so it dies "Invalid episode!" (`:475`) [static read, unverified at runtime].
- Range end must exist, or `:466` dies "Invalid range: episode X not found!".

### 3. Output parsing

#### 3.1 Streams

| Source | Stream | Lines |
|---|---|---|
| `info()` | stdout | `:42-44`. Examples: `Checking dependencies...` (`:604`), `miruro links fetched` (`:286`), `Playing episode N...` (`:470`). |
| `die()` | stderr, then `exit 1` | `:37-40`. |
| `select_quality` fallback warning | stderr | `:273`. Exit stays 0. |
| history unresolved | stderr | `:347`. Entry skipped. |
| history listing | stdout | `:352`. Format `MIRURO_ID\tTITLE - episode N`. |
| `time_until_next_ep` | stdout | `:316-331`. |
| debug player | stdout | `:413`. |
| help, version | stdout | `:99`, `:104`. |
| tput control codes | stdout | `:145`, `:468`, `:479`, `:674-676`. |
| menu program stdout | consumed by ani-cli | `:26`. Never reaches the GUI. |
| player, detached (mpv `*mpv*` with `no_detach=0`) | `/dev/null` | `:419`. |
| player, other branches | `/dev/null` | `:432`, `:434`, `:437`, `:440`, `:445`. |
| player, foreground mpv | inherits ani-cli stdout/stderr | `:421`. |
| download (ffmpeg, yt-dlp) | ffmpeg uses `-loglevel error -stats` (stderr). yt-dlp output unclear [unverified]. | `:381`, `:382`, `:386`. |

#### 3.2 Exit codes

| Code | When | Lines |
|---|---|---|
| 0 | Normal end. Quit from playback menu. `-h`, `-V`, `-D`, `-l`. Debug and download finish. `-N`. `-U` on success. | `:693-695`, `:578`, `:577`, `:567`, `:575`, `:680`, `:334`, `:126` |
| 1 | Every `die()`. `nth` failures at `:631`, `:643`, `:651`, `:666`, `:633`, `:639`. Out of range in loop. | `:39`, `:631`, `:643`, `:651`, `:666`, `:633`, `:639`, `:698` |
| mpv exit code | `--exit-after-play`, no range, mpv branch. Passes through unchanged. | `:422-423` |
| always 0 | Download failure. `download()` returns 1 (`:384`), but nothing checks it (`:439`), and `:680` exits 0 for download. | `:384`, `:439`, `:680` |

#### 3.3 History file (`ani-hsts`)

Written by `update_history` (`:355-367`), once per played episode, including range, download, and debug (`:449`).

Format, one line per show, tab-separated: `EPISODE<TAB>al:ANILIST_ID<TAB>TITLE` (`:364`, `:366`).
- EPISODE is the last played episode, not the next one (`:366`).
- TITLE has tabs and newlines squashed to spaces (`:358`).
- An existing line for the same AniList id is dropped first (`:363`). The new line is appended last, so the file is ordered by recency.
- Legacy `miruro:` ids are normalized to AniList (`:361-362`).

Reader: `process_hist_entry` (`:339-353`) re-resolves the miruro id by title search (`:344-345`), finds the next episode (`:351`), and prints `MIRURO_ID\tTITLE - episode NEXT` (`:352`).

`-D` truncates the file (`:566`). The GUI should not call it without confirmation.

Concurrent ani-cli processes race on this file (read at `:365`, `mv` at `:366`). Serialize playback calls.

### 4. Failure modes and UI mapping

Stderr text is exact from source. Kind names are proposed.

| Condition | Where | Stderr / effect | Exit | UI kind |
|---|---|---|---|---|
| curl missing | `:495` | `Program curl not found` | 1 | DEPENDENCY_MISSING |
| menu program missing | `:608` → `:131` | `Program X not found. Please install it.` | 1 | DEPENDENCY_MISSING |
| no player (Linux) | `:507` | `No player found. Looked for mpv and vlc` | 1 | DEPENDENCY_MISSING |
| player set but missing | `:616` → `:131` | `Program X not found. Please install it.` | 1 | DEPENDENCY_MISSING |
| ffmpeg missing (download) | `:612` | `ffmpeg not found` | 1 | DEPENDENCY_MISSING |
| ani-skip missing (`--skip`) | `:607` → `:131` | `Program ani-skip not found...` | 1 | DEPENDENCY_MISSING |
| flatpak missing | `:615` | `Program flatpak not found...` | 1 | DEPENDENCY_MISSING |
| sed, grep missing | `:605-606` | `Program ... not found...` | 1 | DEPENDENCY_MISSING |
| Cloudflare block | `:168-170` | `Blocked by cloudflare. Try installing curl-impersonate` (curl only) or `Blocked by cloudflare.` | exits via caller | BLOCKED |
| connection error or timeout | `:154-165` | `Connection error: could not fetch URL (HTTP nnn or no HTTP response; curl exit N)` | exits via caller | NETWORK / TIMEOUT |
| non-2xx | `:172-175` | `Request failed: HTTP nnn from URL` | exits via caller | NETWORK |
| no search results | `:652` | `No results found!` | 1 | NO_RESULTS |
| exact match failed | `:659` | `No exact match found for 'Q'!` | 1 | NO_RESULTS |
| empty episode list | `:667` | `Episodes not released yet!` | 1 | NO_RESULTS |
| anime index invalid | `:663` | `Invalid anime selection` | 1 | INVALID_SELECTION |
| episode not in list | `:475` | `Invalid episode!` | 1 | INVALID_SELECTION |
| range invalid | `:465`, `:466` | `Invalid range!` / `Invalid range: episode X not found!` | 1 | INVALID_SELECTION |
| no playable source | `:285`, `:290`, `:292` | `No sources found for sub!` (or dub). Or `Episode not released!`. | 1 | SOURCE_UNAVAILABLE |
| dub not available | `:218`, `:285` | `No sources found for dub!`. No fallback to sub. | 1 | SOURCE_UNAVAILABLE |
| quality not found | `:273` | warning, uses best | 0 | none (warning) |
| history entry unresolved | `:347` | warning, entry skipped | 0 | none |
| player crash, mpv branch | `:422-423` | non-zero exit code | mpv code | PLAYER_FAILED |
| player crash, other branches | `:419`, `:437`, `:445` | none. Detached, never observed. | 0 | not detectable [unverified] |
| download failure | `:384`, `:439`, `:680` | ffmpeg stderr only | 0 | check output file exists |

Parse failure cannot be distinguished from "no results". An empty `miruro_search` (`:181-187`) is `No results found!`. An empty episode grep (`:194-195`) is `Episodes not released yet!`. An empty media parse (`:262`) is `No sources found`. Treat these as one bucket, or compare HTTP 200 body length to detect layout change.

Subshell quirk: `die` inside `miruro_curl` (`:152-178`) runs inside `$(...)` (`:181`, `:193`, `:214`, `:243`). It exits only the subshell. The caller returns 1 (`:181`, `:193`, `:214`) and then dies again (`:285`) or exits (`:651`, `:666`). The user sees two messages, e.g. `Connection error...` then `No sources found for sub!`. m3u8 playlist fetches (`:243-244`) suppress stderr and `continue` silently.

Quality fallback (`:270-276`): `worst` needs labels starting with 3-4 digits. Lines with empty trailing `|SUB` are de-prioritized (`:275-276`).

Timeouts in ani-cli:
- Only `miruro_curl` has `--max-time 10` (`:154`). Each call is capped at 10 s, but one media resolve chains several calls (`:214`, `:243-244`).
- No timeout on: `time_until_next_ep` (`:300`, `:321`), subtitle fetch (`:376`), `update_script` (`:112`), the player, or ffmpeg/yt-dlp.

Suggested GUI timeouts, not measured:
- Search: 30 s (one call, plus slack).
- Episode list: 30 s (one call, `:193`).
- Links (`-S` plus `-e`, debug): 90 s (up to 1 + N playlist calls).
- Play: no wall timeout. Track the process. Cancel by killing the process group (`nohup`/`&` children are in the group).
- Download: no wall timeout. Stall timeout of 60 s on output growth.

### 5. Backend interface (C++ abstract class equivalent; Python sketch kept for readability)

Lives in `ani_desk/backend/base.py`. Reimplementing scraping is not part of this layer. Only the ani-cli adapter implements it. The `kind` mapping is in section 4.

```python
from __future__ import annotations

from dataclasses import dataclass
from enum import Enum
from pathlib import Path
from typing import Protocol


class BackendErrorKind(Enum):
    DEPENDENCY_MISSING = "dependency_missing"
    NETWORK = "network"
    TIMEOUT = "timeout"
    BLOCKED = "blocked"
    NO_RESULTS = "no_results"
    INVALID_SELECTION = "invalid_selection"
    SOURCE_UNAVAILABLE = "source_unavailable"
    PLAYER_FAILED = "player_failed"
    UNKNOWN = "unknown"


class BackendError(Exception):
    def __init__(
        self,
        kind: BackendErrorKind,
        message: str,
        raw_stderr: str,
        exit_code: int | None = None,
    ) -> None:
        super().__init__(message)
        self.kind = kind
        self.message = message
        self.raw_stderr = raw_stderr
        self.exit_code = exit_code


@dataclass(frozen=True, slots=True)
class SearchResult:
    index: int
    title: str


@dataclass(frozen=True, slots=True)
class AnimeRef:
    query: str
    index: int


@dataclass(frozen=True, slots=True)
class PlayRequest:
    anime: AnimeRef
    episode_spec: str
    dub: bool
    quality: str
    exit_after_play: bool
    skip_intro: bool
    player: str
    player_flags: tuple[str, ...]
    history_dir: Path
    menu_capture_dir: Path


@dataclass(frozen=True, slots=True)
class DownloadRequest:
    anime: AnimeRef
    episode_spec: str
    dub: bool
    quality: str
    output_dir: Path
    temp_dir: Path
    history_dir: Path
    menu_capture_dir: Path


@dataclass(frozen=True, slots=True)
class ProcessOutcome:
    exit_code: int
    stderr: str


class AnimeBackend(Protocol):
    def check_dependencies(self) -> tuple[str, ...]: ...

    def search(self, query: str, timeout_seconds: float) -> tuple[SearchResult, ...]: ...

    def episodes(self, anime: AnimeRef, timeout_seconds: float) -> tuple[str, ...]: ...

    def play(self, request: PlayRequest) -> ProcessOutcome: ...

    def download(self, request: DownloadRequest, stall_timeout_seconds: float) -> ProcessOutcome: ...
```

Notes:
- `check_dependencies` returns missing program names. Must check `sed`, `grep`, the menu program, the player, `curl`, plus ffmpeg for download.
- `search` returns indexes. The title for a single result is not available (see 2.2). Use the query as fallback.
- `play` and `download` block. Run them in a worker thread and kill the process group to cancel.
- Run every call with stdin on a pty (see 2.3).

### 6. Unverified

- [unverified] Capture trick at runtime, including pty behavior and `dep_ch` on an absolute path.
- [unverified] Search result order is deterministic between calls with the same query.
- [unverified] Exit code of the playback loop (`:682-700`) after the capture menu returns 1.
- [unverified] Exit tracking for non-mpv players. `wait` (`:450`) only applies when `menu_program != fzf`, and only if the child is a job of the shell.
- [unverified] `tput` missing → stderr noise only. Not checked at startup.
- [unverified] `curl-impersonate` variants named at `:495` (`curl_firefox135`, `curl_chrome136`, `curl_chrome116`, `curl_ff117`, `curl_safari260_ios` at `:505`). Their behavior and whether the forced `-A` UA (`:486`) breaks impersonation.
- [unverified] `ani-skip` behavior and output format. Not in this file.
- [unverified] miruro.cx availability and page format. Parsers at `:180-187`, `:190-196`, `:211-264` were not tested against the live site.
- [unverified] ffmpeg `-stats` output format for progress parsing.
- [unverified] Behavior of `help_info` `%s` substitutions (`:99`). Cosmetic only.
- [unverified] Whether `-e 0` is really broken. Read only.

# Ani-Desk distro support research

Legend: `[unverified]` = not confirmed against a package index or upstream source.

## Distro and package-manager detection

Read `/etc/os-release` (`ID`, `ID_LIKE`). ID values below are from distro knowledge `[unverified]` against live files.

| Distro | ID | ID_LIKE | Package manager |
|---|---|---|---|
| Arch Linux | `arch` | - | pacman |
| CachyOS | `cachyos` | `arch` | pacman |
| Ubuntu | `ubuntu` | `debian` | apt |
| Debian 13 | `debian` | - | apt |
| Linux Mint 22 | `linuxmint` | `ubuntu debian` | apt |
| Fedora | `fedora` | - | dnf |
| Pop!_OS | `pop` | `ubuntu debian` | apt |
| SteamOS | `steamos` | `arch` | pacman (read-only root, user-level only) |
| openSUSE Tumbleweed | `opensuse-tumbleweed` | `suse opensuse` | zypper |
| openSUSE Leap 16 | `opensuse-leap` | `suse opensuse` | zypper |

Mapping order: ID first, then ID_LIKE. `steamos` → user-level only, never pkexec, never `steamos-readonly`.

Dependency check (shutil.which): `ani-cli`, `mpv`, `fzf`, `curl`, `yt-dlp`, `ffmpeg`, `ani-skip`.

Note: `ani-cli` itself checks `dep_ch` for sed, grep, menu program, player, and `command -v yt-dlp` in download; it also resolves ffmpeg via `command -v`.

## Per-distro packages

Columns: ani-cli / mpv / fzf / curl / yt-dlp / ffmpeg / ani-skip / install command.

| Distro | ani-cli | mpv | fzf | curl | yt-dlp | ffmpeg | ani-skip | Install command |
|---|---|---|---|---|---|---|---|---|
| Arch | AUR `ani-cli` (version conflicting: 5.0-1 seen on AUR page, 4.9-1 seen in search snippet) | repo | repo | repo | repo | repo | AUR `ani-skip-git` only | `sudo pacman -S --needed mpv fzf curl yt-dlp ffmpeg` then user runs `yay -S ani-cli` (AUR, never pkexec) |
| CachyOS | not in CachyOS repo found, AUR only | repo | repo | repo | repo | repo | AUR `ani-skip-git` only | same as Arch, `ani-cli` via AUR |
| Ubuntu 24.04 (noble) | universe 4.8-1 | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo, old version likely `[unverified]` | repo `[unverified]` | not packaged | `sudo apt install ani-cli mpv fzf curl yt-dlp ffmpeg` |
| Ubuntu 26.04 (resolute) | universe 4.10-1 | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | not packaged | `sudo apt install ani-cli mpv fzf curl yt-dlp ffmpeg` |
| Debian 13 (trixie) | 4.10-1 | repo `[unverified]` (`mpv or vlc` dep) | repo (dep) | repo (dep) | repo `[unverified]` | repo (dep) | not packaged | `sudo apt install ani-cli mpv fzf curl yt-dlp ffmpeg` |
| Linux Mint 22 | inherits Ubuntu noble universe 4.8-1 `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | not packaged | `sudo apt install ani-cli mpv fzf curl yt-dlp ffmpeg` `[unverified]` |
| Fedora (current) | no official package found; COPR `derisis13/ani-cli` (4.10.0-1 build) | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | RPM Fusion needed for full build | not packaged | `sudo dnf copr enable derisis13/ani-cli && sudo dnf install ani-cli mpv fzf curl yt-dlp` then `sudo dnf swap ffmpeg-free ffmpeg --allowerasing` after RPM Fusion free enabled |
| Pop!_OS | inherits Ubuntu universe `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | not packaged | `sudo apt install ani-cli mpv fzf curl yt-dlp ffmpeg` `[unverified]` |
| openSUSE Tumbleweed | no official package found; COPR `derisis13/ani-cli` has Tumbleweed build | repo `[unverified]`, Packman codec gaps noted | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | Packman needed for full build | not packaged | `sudo zypper install mpv fzf curl yt-dlp ffmpeg` then Packman codecs via `opi codecs` or zypper `--from packman` |
| openSUSE Leap 16 | no package found | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | repo `[unverified]` | Packman `[unverified]` | not packaged | `sudo zypper install mpv fzf curl yt-dlp ffmpeg` `[unverified]` |
| SteamOS | not packaged; upstream script into `~/.local/bin` | flatpak `io.mpv.Mpv` | `[unverified]` (static binary or distrobox) | present `[unverified]` | standalone binary into `~/.local/bin` | `[unverified]` (static build or distrobox) | not packaged | no pkexec, no `steamos-readonly`. `flatpak install --user flathub io.mpv.Mpv` |

Notes:

- ani-cli upstream deps (README): grep, sed, curl, mpv, yt-dlp, ffmpeg (fallback downloader), fzf, patch (self-update), optional ani-skip.
- Debian 13 ani-cli deps: aria2, curl, ffmpeg, fzf, gawk, mpv or vlc, openssl; suggests rofi.
- Debian tracker says 4.14.0-1 migrated to testing May 2026 (conflicts with trixie 4.10-1 stable). Version pin not decided.
- ani-cli is AUR on Arch. Not found in CachyOS repos.
- ani-cli not found in official Fedora or openSUSE repos. Only COPR found.
- ani-skip: only AUR `ani-skip-git` found (provides `ani-skip`, upstream `synacktraa/ani-skip`). AUR page history: broken after 1.2.1 restructure, maintainer says fixed 2026-06-11 per comment snippet. Not verified on page (Anubis blocked fetch). Not in any other distro repo found.
- ani-skip works with mpv only (ani-cli `ANI_CLI_SKIP_INTRO`). Install is copy `ani-skip` into PATH and `skip.lua` into `~/.config/mpv/scripts/`.
- ffmpeg Fedora: `ffmpeg-free` ships without libx264/libx265. Full build via RPM Fusion: `sudo dnf swap ffmpeg-free ffmpeg --allowerasing`. Community sources only.
- ffmpeg openSUSE: Packman required for full codecs. Proprietary codecs not on openSUSE infra. Packman is third-party, not supported by openSUSE. Full vendor change affects every Packman-provided package. Use `opi codecs` (openSUSE Build Service Package Installer).

## Install guidance flow

1. App detects missing deps via shutil.which.
2. App shows exact command for the detected distro.
3. User confirms in UI.
4. App runs `pkexec <pkgmgr> <args>` for repo packages: `pacman -S`, `apt install`, `dnf install`, `zypper install`.
5. AUR packages (Arch, CachyOS): never via pkexec. Show `yay -S ani-cli` or `paru -S ani-cli` for the user to run in their own terminal.
6. SteamOS: never pkexec, never `steamos-readonly`. Use:
   - mpv: `flatpak install --user flathub io.mpv.Mpv`. Launch `flatpak run io.mpv.Mpv`.
   - ani-cli: copy script into `~/.local/bin/ani-cli` (from git clone or pinned release file). `chmod +x`.
   - ani-skip: copy into `~/.local/bin/ani-skip`, and `skip.lua` into `~/.config/mpv/scripts/` (flatpak mpv: `~/.var/app/io.mpv.Mpv/config/mpv/scripts/`) `[unverified]`.
   - yt-dlp: `curl -L https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_linux -o ~/.local/bin/yt-dlp && chmod a+rx ~/.local/bin/yt-dlp`. Official wiki method.
   - fzf, ffmpeg: static builds into `~/.local/bin` or distrobox `[unverified]`.
   - Ensure `~/.local/bin` is on PATH.
7. Other distros with no repo package (Leap 16 fallback, Fedora/openSUSE ani-cli): copy ani-cli into `~/.local/bin` (user-level, no sudo).
8. ani-cli flatpak mpv detection: ani-cli player fallback includes `$HOME/.local/share/flatpak/app/io.mpv.Mpv/` and `/var/lib/flatpak/app/io.mpv.Mpv/`. It runs `flatpak run io.mpv.Mpv --referrer=...` when it picks flatpak mpv. Dependency check for flatpak mpv uses `dep_ch flatpak`.

Upstream install methods (from README) for reference: apt, dnf COPR, AUR, Gentoo GURU, Homebrew, Termux, Scoop, Steam Deck script, git clone + copy to `/usr/local/bin` (sudo). No first-party curl-install script found.

## Packaging

Every format installs the command twice: `Ani-Desk` and a lowercase `ani-desk` symlink (or wrapper) next to it.

- **AUR (Arch/CachyOS)**: PKGBUILD runs `cmake --install`, giving `/usr/bin/Ani-Desk` and symlink `/usr/bin/ani-desk`. Depends `qt6-base qt6-declarative curl mpv grep sed`. Optdepends: `ani-cli` (AUR), `yt-dlp`, `ffmpeg`, `fzf`, `ani-skip-git`.
- **.deb (Debian/Ubuntu/Mint/Pop)**: `dpkg-deb --build`. `packaging/debian/build-deb.sh` stages `cmake --install`: `/usr/bin/Ani-Desk`, symlink `/usr/bin/ani-desk`, `.desktop` in `/usr/share/applications/`. Depends: Qt 6 runtime + `qml6-module-*` packages, `mpv`, `curl`. Recommends: `ani-cli, mpv, fzf, curl, yt-dlp, ffmpeg`.
- **.rpm (Fedora, openSUSE)**: spec file. Installs `/usr/bin/Ani-Desk` + `/usr/bin/ani-desk` symlink via `cmake --install`. Requires Qt 6 QML runtime packages `[unverified names]`. Recommends `ani-cli, mpv, fzf, curl, yt-dlp, ffmpeg`. Use COPR for Fedora and OBS for openSUSE `[unverified]` path.
- **AppImage (all)**: installer copies to `~/.local/bin/Ani-Desk`, symlinks `~/.local/bin/ani-desk`, and copies `.desktop` to `~/.local/share/applications/`. Use `appimagetool` `[unverified]`. Bundle Qt 6 libs + QML modules via linuxdeploy-plugin-qt [unverified]. Dependencies still on host PATH.
- **Flatpak**: app id `io.github.infectedwarelol.AniDesk`. Flatpak export: `/var/lib/flatpak/exports/bin` or `~/.local/share/flatpak/exports/bin`, named after app id, not `Ani-Desk`. Ship `~/.local/bin/Ani-Desk` wrapper (plus `~/.local/bin/ani-desk` symlink to it):

  ```
  #!/bin/sh
  exec flatpak run io.github.infectedwarelol.AniDesk "$@"
  ```

  Sandbox issue: ani-cli, mpv, fzf, yt-dlp, ffmpeg not in sandbox by default. Options: bundle (hard), or `flatpak-spawn --host` with `--talk-name=org.freedesktop.Flatpak` permission `[unverified]`. Flatpak mpv works via `org.freedesktop.Flatpak` sub-sandbox only if host talk allowed. Decide before shipping.
- Stack: C++20 + Qt 6 (QML).

## Per-distro known differences

| Distro | Status | Notes |
|---|---|---|
| Arch | untested | to be filled during testing |
| CachyOS | untested | to be filled during testing |
| Ubuntu 24.04 | untested | to be filled during testing |
| Ubuntu 26.04 | untested | to be filled during testing |
| Debian 13 | untested | to be filled during testing |
| Linux Mint 22 | untested | to be filled during testing |
| Fedora (current) | untested | to be filled during testing |
| Pop!_OS | untested | to be filled during testing |
| openSUSE Tumbleweed | untested | to be filled during testing |
| openSUSE Leap 16 | untested | to be filled during testing |
| SteamOS | untested | to be filled during testing |

## Sources

- https://aur.archlinux.org/packages/ani-cli
- https://packages.debian.org/trixie/ani-cli
- https://packages.ubuntu.com/questing/ani-cli
- https://packages.ubuntu.com/resolute/source/ani-cli (via search)
- https://copr.fedorainfracloud.org/coprs/derisis13/ani-cli
- https://github.com/pystardust/ani-cli
- https://github.com/synacktraa/ani-skip
- https://aur.archlinux.org/packages/ani-skip-git
- https://github.com/yt-dlp/yt-dlp/wiki/Installation
- https://flathub.org/apps/io.mpv.Mpv
- https://rpmfusion.net/Howto/Multimedia
- https://en.opensuse.org/SDB:Install_Packman_codecs
- https://distrobox.it/posts/steamdeck_guide
