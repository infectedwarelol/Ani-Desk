# Ani-Desk C++ ↔ QML contract

Stack: C++20, Qt 6.5+ (Core, Gui, Network, Qml, Quick, QuickControls2). CMake + Ninja. No other dependencies. Executable name: `Ani-Desk`. No source comments anywhere.

## Layout

```
CMakeLists.txt
src/main.cpp
src/ProcessRunner.{h,cpp}
src/AniCliBackend.{h,cpp}
src/AniListClient.{h,cpp}
src/ImageCacheProvider.{h,cpp}
src/MpvIpcWatcher.{h,cpp}
src/Storage.{h,cpp}
src/LibraryController.{h,cpp}
src/DependencyChecker.{h,cpp}
src/GamepadInput.{h,cpp}
src/menu-capture.sh
qml/Main.qml qml/Theme.qml qml/HomePage.qml qml/HeroBanner.qml qml/PosterRow.qml
qml/PosterCard.qml qml/SearchPage.qml qml/DetailPage.qml qml/EpisodeGrid.qml
qml/DependencyPage.qml qml/ErrorPanel.qml qml/FocusFrame.qml
data/Ani-Desk.desktop
packaging/arch/PKGBUILD
packaging/debian/build-deb.sh
```

QML module: `qt_add_qml_module(Ani-Desk URI AniDesk VERSION 1.0 QML_FILES qml/...)`. `Theme.qml` is a singleton (`pragma Singleton`, CMake sets `QT_QML_SINGLETON_TYPE TRUE`). Entry: `engine.loadFromModule("AniDesk", "Main")`.
`menu-capture.sh` is installed to `${CMAKE_INSTALL_LIBEXECDIR}/ani-desk/menu-capture.sh` (mode 755). At runtime it is found at `QCoreApplication::applicationDirPath() + "/../libexec/ani-desk/menu-capture.sh"`, and if that is missing, at `applicationDirPath() + "/menu-capture.sh"` (the build dir, where CMake copies it).

## Context properties (set in main.cpp)

`library` (LibraryController*), `dependencies` (DependencyChecker*). Image provider id `cache`: QML loads `"image://cache/" + encodeURIComponent(remoteUrl)`.

### Show (QVariantMap)
`title` string (ani-cli title), `query` string, `index` int (1-based ani-cli result index), `anilistId` int (0 if none), `coverUrl` string (remote AniList coverImage.extraLarge or ""), `bannerUrl` string (remote bannerImage or ""), `description` string (AniList HTML), `episodesTotal` int, `score` int (averageScore, 0 if none), `year` int.

### Error (QVariantMap)
`kind`: one of `missingBinary`, `missingDependency`, `noResults`, `network`, `parseFailure`, `timeout`, `playerCrashed`, `unknown`. `title` string, `message` string (human readable), `stderr` string (raw ANSI-stripped stderr).

### LibraryController
Properties (all NOTIFY):
- `bool busy`, `QString busyMessage`
- `QVariantList trending`, `QVariantList popular` (AniList Media as Show maps with `query`=romaji/english title, `index`=0, meaning “not yet resolved”)
- `QVariantList continueWatching`: Show + `episode` string, `progress` real 0..1, `positionSeconds` real
- `QVariantList favorites` (Show), `QVariantList history` (Show + `episode`, `watchedAt` ISO string)
- `QString mode` ("sub"|"dub"), `QString quality` ("best"|"1080p"|"720p"|"480p"|"worst"), `bool skipIntro`, `bool discordPresence` (default true) — writable, persisted. `discordPresence` drives Discord Rich Presence over Discord's local IPC socket; the client ID comes from the CMake cache entry `ANI_DESK_DISCORD_CLIENT_ID`, and an empty ID leaves presence inert
- `bool playing`

Invokables:
- `void search(QString query)` → `searchFinished(QVariantList shows)` or `backendFailed(QVariantMap error)`
- `void openShow(QVariantMap show)`: if `index` == 0, runs ani-cli search with `show.query` and picks the result whose title equals any AniList title (case-insensitive), else result 1; emits `showResolved(QVariantMap show)`. Then lists episodes → `episodesLoaded(QString title, QStringList episodes)`. Errors → `backendFailed`.
- `void play(QVariantMap show, QString episode)` → `playbackStarted(QString title, QString episode)`, then `playbackFinished(QString title, QString episode)`. Errors → `backendFailed`. Resumes from saved position when that episode is in continueWatching.
- `void cancel()` kills the running backend process.
- `void toggleFavorite(QVariantMap show)`, `bool isFavorite(QString title)`
- `double episodeProgress(QString title, QString episode)` 0..1
- `void refreshHome()`

### DependencyChecker
Properties: `QVariantList items` [{`name`, `required` bool, `found` bool, `purpose` string}], `bool ready` (all required found), `QString distroName`, `QString distroId`, `QString installCommand` (exact command shown to the user, without pkexec), `bool canInstallWithPkexec` (false on SteamOS or when pkexec missing), `QString manualSteps` (AUR / user-level steps the app will not run), `bool installing`.
Invokables: `refresh()`, `runInstall()` → `installFinished(bool ok, QString log)`.
Required: `ani-cli`, `mpv` (or Flatpak `io.mpv.Mpv`), `curl`, `grep`, `sed`. Optional: `fzf`, `yt-dlp`, `ffmpeg`, `ani-skip`.

## Keys (keyboard and gamepad identical)

GamepadInput reads `/dev/input/js*` (linux/joystick.h) and posts QKeyEvents to `QGuiApplication::focusObject()`:
D-pad / left stick → `Key_Up/Down/Left/Right`; A(0) → `Key_Return`; B(1) → `Key_Escape`; X(2) → `Key_F`; Y(3) → `Key_Slash`; LB(4) → `Key_PageUp`; RB(5) → `Key_PageDown`; Start(7) → `Key_Menu`.
QML: Return/Enter/Space activate, Escape/Backspace go back, `/` or Ctrl+F opens search, `F` toggles favorite on focused show, PageUp/PageDown jump rows, Menu opens settings (mode/quality/skip).

## ani-cli invocation (backend reference)

All runs: env `ANI_CLI_MENU=<menu-capture.sh>`, `ANI_CLI_HIST_DIR=$XDG_STATE_HOME/ani-desk/ani-cli`, `ANI_DESK_CAPTURE=<temp file>`, `TERM=dumb`, `ANI_CLI_MODE=sub|dub`, `ANI_CLI_QUALITY=<q>`, stdin = pty slave (ani-cli:518-521 swaps the menu to rofi/dmenu when stdin is not a tty).
`menu-capture.sh` receives the prompt as its last arg, writes `"<prompt>\n"` then stdin to `$ANI_DESK_CAPTURE`, prints nothing, exits 0.
- Search: `ani-cli <query>` → nth() calls menu with lines `N title`; ani-cli exits 1 with “Invalid anime selection”. Capture prompt `Select anime: ` → parse lines. If the capture prompt is `Select episode: `, there was exactly one result: title = query, index 1, and the captured lines are its episodes.
- Episodes: `ani-cli -S <index> <query>` → capture prompt `Select episode: `, one episode per line.
- Play: `ani-cli -S <index> -e <ep> --no-detach --exit-after-play [--dub] [-q <q>] [--skip] <query>` with `ANI_CLI_PLAYER_FLAGS="--input-ipc-server=<sock> [--start=<sec>]"`. Exit code = mpv exit code. 0 and 4 are normal quits.
- Errors on stderr via die(): “Program X not found” → missingDependency; “No results found!” → noResults; “Connection error”, “Blocked by cloudflare”, “Request failed” → network; “No sources found”, “Episode not released”, “Invalid episode” → parseFailure.
- Timeouts: search 40 s, episodes 40 s, play until the mpv socket appears 60 s, then none.

## Additions (UI round 2)

### Source layout
`src/backend/` (ProcessRunner, AniCliBackend, menu-capture.sh), `src/metadata/` (AniListClient, AniListQueries), `src/storage/` (Storage), `src/system/` (DependencyChecker, OsRelease), `src/input/` (GamepadInput, MpvIpcWatcher stays in backend), `src/ui/` (LibraryController split into LibraryController + PlaybackSession / HomeCatalog as needed, ImageCacheProvider), `src/main.cpp`. Files over ~400 lines are split. Include order: own header, project headers, Qt headers, system headers, each block alphabetical.

### Home categories
`LibraryController`:
- `Q_PROPERTY(QVariantList homeRows READ homeRows NOTIFY homeRowsChanged)`: ordered list of `{ key, title, kind, items, loading, loaded }`. `kind` is `"progress"` for continue watching, else `"poster"`. Keys in order: `continueWatching`, `favorites`, `trending`, `popularSeason`, `airingNow`, `topRated`, `upcoming`, `genre:Action`, `genre:Romance`, `genre:Comedy`, `genre:Fantasy`, `genre:Slice of Life`, `genre:Sci-Fi`, `history`. Local rows (continueWatching, favorites, history) are always `loaded: true`.
- `Q_INVOKABLE void loadHomeRow(QString key)`: fetches an AniList row once (no-op when loaded or loading). QML calls it when a row delegate becomes visible (lazy load).
- `Q_INVOKABLE QVariantMap homeRow(QString key)` and `signal homeRowChanged(QString key)`: a row delegate refreshes only its own row, so loading one row never resets the others (`homeRowsChanged` only adds/removes rows).
- `trending` property stays (hero uses the first 5); `trendingChanged` fires only when the trending row changes.
AniList queries (perPage 20, type ANIME, isAdult false): popularSeason `sort: POPULARITY_DESC, season, seasonYear` (current); airingNow `status: RELEASING, sort: POPULARITY_DESC`; topRated `sort: SCORE_DESC`; upcoming `season, seasonYear` of next season, `sort: POPULARITY_DESC`; genre rows `genre: "<name>", sort: POPULARITY_DESC`.
Show maps also carry `genres` (string list) and `format` string.

### Live search suggestions
- `Q_INVOKABLE void suggest(QString text)` → `signal suggestionsReady(QString text, QVariantList shows)`. AniList `Page(perPage: 20) { media(search, type: ANIME, isAdult: false, sort: SEARCH_MATCH) }`; only the latest text is answered. Empty text answers with the trending row. Shows carry `index` 0, so opening one resolves the ani-cli source through `openShow`. QML debounces typing by 300 ms.

### Episode metadata
- `signal episodeDetailsLoaded(QString title, QVariantList details)`: one entry per ani-cli episode, in ani-cli order: `{ episode, number (real), title, thumbnailUrl }`. Emitted after `episodesLoaded`, once AniList `Media(id) { streamingEpisodes { title thumbnail } }` answers (or with empty title/thumbnail on failure). Matching: parse “Episode N” from the AniList title (`/Episode\s+(\d+(\.\d+)?)/i`), else use list position + 1; the text after “ - ” is the episode title.
- The ani-cli episode list decides what is playable; AniList only decorates.
