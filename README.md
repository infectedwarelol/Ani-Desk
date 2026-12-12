# Ani-Desk

Created by [@infectedwarelol](https://github.com/infectedwarelol).

![The Ani-Desk home page with the featured banner and the Trending now row](screenshots/home.png)

Ani-Desk is a streaming-style desktop app for [ani-cli](https://github.com/pystardust/ani-cli) on Linux and Windows. It puts a big featured banner, rows of posters, a search page that answers as you type, episode thumbnails and a My list page in front of ani-cli, and plays everything in mpv. It is written in C++ with Qt 6, starts fast, and works the same with a keyboard, a mouse or a gamepad. All the art comes from AniList at full resolution and is cached on disk. Ani-Desk never scrapes anything itself: every search and every stream goes through ani-cli.

| Rows | Search | Episodes |
| --- | --- | --- |
| ![Popular this season and Airing now rows](screenshots/rows.png) | ![Live search results for frieren](screenshots/search.png) | ![The detail page with episode thumbnails](screenshots/detail.png) |

| Settings |
| --- |
| ![Settings with audio mode, quality, skip intro, subtitle timing and Discord status](screenshots/settings.png) |

## Install

### Arch Linux

Download `ani-desk-0.2.0-1-x86_64.pkg.tar.zst` from the [latest release](https://github.com/infectedwarelol/Ani-Desk/releases/latest), then install it with ani-cli from the AUR:

```bash
sudo pacman -U ani-desk-0.2.0-1-x86_64.pkg.tar.zst
yay -S ani-cli
```

Or build the package yourself:

```bash
git clone https://github.com/infectedwarelol/Ani-Desk.git ~/Ani-Desk
cd ~/Ani-Desk/packaging/arch
makepkg -si
```

### Debian and Ubuntu

Download `ani-desk_0.2.0_amd64.deb` from the [latest release](https://github.com/infectedwarelol/Ani-Desk/releases/latest), then:

```bash
sudo apt install ./ani-desk_0.2.0_amd64.deb
```

Install ani-cli from its [install guide](https://github.com/pystardust/ani-cli#install), since most Debian and Ubuntu versions don't package it.

Or build the `.deb` yourself:

```bash
git clone https://github.com/infectedwarelol/Ani-Desk.git ~/Ani-Desk
cd ~/Ani-Desk
packaging/debian/build-deb.sh
sudo apt install ./dist/ani-desk_0.2.0_amd64.deb
```

### Any other distro

You need CMake, Ninja, a C++20 compiler and Qt 6 (Base, Declarative), plus mpv, curl and ani-cli at runtime.

```bash
git clone https://github.com/infectedwarelol/Ani-Desk.git ~/Ani-Desk
cd ~/Ani-Desk
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

### Windows

Ani-Desk runs ani-cli through Git Bash, so install these first, from PowerShell:

```powershell
winget install Git.Git
scoop bucket add extras
scoop install ani-cli mpv
```

Then download `Ani-Desk-windows-x64` from the latest successful run of the [build workflow](https://github.com/infectedwarelol/Ani-Desk/actions/workflows/build.yml), unzip it anywhere and start `Ani-Desk.exe`.

Or build it yourself with Qt 6.8 or newer, CMake, Ninja and Visual Studio 2022, from a Developer PowerShell:

```powershell
git clone https://github.com/infectedwarelol/Ani-Desk.git
cd Ani-Desk
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build
cmake --install build --prefix "$PWD\dist"
```

`dist\bin\Ani-Desk.exe` has every Qt file it needs next to it. Windows support is new and only built by CI so far, so please open an issue if something doesn't work.

On Linux, every install puts `Ani-Desk` and `ani-desk` on your PATH and adds Ani-Desk to your app menu. If ani-cli, mpv or anything else is missing, Ani-Desk opens on a page that says what's missing and the command to install it for your distro.

## Supported platforms

| Platform | Status |
| --- | --- |
| Arch Linux | Stable |
| CachyOS | Stable |
| Debian, Ubuntu, Linux Mint, Pop!_OS | Packaged (`.deb`), not tested yet |
| Fedora, openSUSE, SteamOS | Builds from source, not tested yet |
| Windows 10 and 11 | Built by CI, not tested yet |

Stable means a full search, browse and play run passed on that system. Details are in [docs/PLATFORMS.md](docs/PLATFORMS.md).

## Update

Download the new package from the [latest release](https://github.com/infectedwarelol/Ani-Desk/releases/latest) and install it the same way. It replaces the old version; your list and watch history stay.

## Use

Start it from your app menu, or from a terminal:

```bash
ani-desk
```

| Keyboard | Gamepad | Action |
| --- | --- | --- |
| Arrow keys | D-pad or left stick | Move around |
| Enter | A | Open or play |
| Esc or Backspace | B | Go back |
| `/` or Ctrl+F | Y | Search |
| F | X | Add to or remove from My list |
| Menu | Start | Settings |

The mouse and scroll wheel work everywhere. Hover a row to get the arrows that scroll it. Shift and the scroll wheel, or a sideways swipe on a touchpad, move a row by the same amount as one click on its arrows.

## What it does

- **Home.** A featured banner that cycles through trending shows, then Continue watching, Trending now, Latest episodes (shows with an episode that just aired, newest first), Popular this season, Airing now, Top rated, Upcoming and genre rows. Rows load as you scroll down to them.
- **Search.** Shows trending titles when the field is empty, then AniList matches as you type. The **Newest first** button puts the latest version of a show on top, so the 2011 Hunter x Hunter comes before the 1999 one. Press Enter to see every source ani-cli finds.
- **Details.** A big backdrop, the poster, score, year, episode count and synopsis, a Back button, Play or Resume, sub or dub, and quality. **More in this series** lists the sequels and prequels, newest first, so Naruto leads straight to Shippuden and Boruto.
- **Episodes.** Every episode as a card with its thumbnail and title from AniList, or from [Kitsu](https://kitsu.app) when AniList has none, and a plain numbered card when it doesn't.
- **Playback.** Plays in mpv through ani-cli. Ani-Desk follows the position and picks up where you stopped next time. If a source's subtitles are early or late, set **Subtitle timing** in Settings, or press `z` and `x` in mpv. Ani-Desk keeps that offset for the next episodes.
- **Discord status.** While you watch, your Discord profile shows the anime, the episode number and title, the episode's picture, a progress bar, and a **Get Ani-Desk Now!** button that links here. It clears when you stop. It's on by default; turn off **Discord status** in Settings and it disappears at once, no restart needed. If Discord isn't open, Ani-Desk just keeps trying quietly in the background.
- **My list.** Your saved shows, and Continue watching with a progress bar on each poster.
- **Errors.** When ani-cli fails, you get a readable message and a button that shows its full log. Nothing waits forever: every call has a timeout.

## Under the hood

Ani-Desk is C++20 and Qt 6 Quick, built with CMake.

| Folder | Does |
| --- | --- |
| `src/backend` | Runs ani-cli without fzf, reads its menus, starts playback and follows mpv over its IPC socket |
| `src/metadata` | AniList queries for rows, search, artwork and episode thumbnails |
| `src/storage` | My list, watch history and settings as JSON in your XDG folders |
| `src/system` | Checks dependencies and reads your distro from `/etc/os-release` |
| `src/input` | Gamepad support |
| `src/ui` | The bridge between C++ and QML, and the image cache |
| `qml` | Every page and component |

More detail is in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/CONTRACT.md](docs/CONTRACT.md). Tested platforms are in [docs/PLATFORMS.md](docs/PLATFORMS.md).

## Where things are kept

| What | Where |
| --- | --- |
| My list and history | `~/.local/share/ani-desk/` |
| Settings | `~/.config/ani-desk/settings.json` |
| Cached art | `~/.cache/ani-desk/` (trimmed once it passes 512 MiB) |

On Windows the same files live in `%APPDATA%\ani-desk` and `%LOCALAPPDATA%\ani-desk`.

## Uninstall

Arch:

```bash
sudo pacman -R ani-desk
```

Debian and Ubuntu:

```bash
sudo apt remove ani-desk
```

Built from source:

```bash
sudo xargs rm < ~/Ani-Desk/build/install_manifest.txt
```

Your list, settings and cache stay. To remove them too:

```bash
rm -rf ~/.local/share/ani-desk ~/.config/ani-desk ~/.cache/ani-desk
```

## If something looks off

- **It opens on the dependency page.** Install what it lists, then press Refresh.
- **Search or play fails.** Open the log under the error. Most of the time ani-cli needs an update: `yay -S ani-cli` on Arch, or follow its install guide elsewhere.
- **A poster is a plain text card.** AniList has no art for that show, or the image failed to load. It retries next time.
- **Nothing plays.** Check that `mpv` works on its own and that `ani-cli` can play the show from a terminal.

## Credits

Built on [ani-cli](https://github.com/pystardust/ani-cli), [mpv](https://mpv.io), [Qt](https://www.qt.io), the [AniList API](https://anilist.co) and the [Kitsu API](https://kitsu.app). Ani-Desk is not affiliated with any of them.

## Is this legal?

Yes. Ani-Desk is a front end, not a streaming site, and it is not a copy of one.

- **It hosts nothing.** There are no videos, no subtitles and no copies of anyone's catalogue in this repository or in the app. Ani-Desk has no servers of its own.
- **It scrapes nothing.** Every search and every stream is done by [ani-cli](https://github.com/pystardust/ani-cli), a separate open source tool you install yourself. Ani-Desk only starts ani-cli, reads its menus and hands the result to mpv, the same way you would by typing the command in a terminal.
- **The art and descriptions are public metadata.** Posters, banners, synopses, scores and episode thumbnails come from the public [AniList API](https://anilist.co) and [Kitsu API](https://kitsu.app), which exist for apps like this one. They are cached on your own computer only.
- **It copies no one's look.** The interface is original. It uses a familiar rows-of-posters layout, but no names, logos, artwork or code from any streaming service.
- **It's open source.** Everything it does is in this repository for anyone to read.

What you choose to watch, and whether it is licensed where you live, is up to you, as it is with any browser or media player. If you can, support the shows you love through official releases and licensed streaming services.
