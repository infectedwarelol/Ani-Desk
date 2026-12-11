# Ani-Desk

Created by [@infectedwarelol](https://github.com/infectedwarelol).

![The Ani-Desk home page with the featured banner and the Trending now row](screenshots/home.png)

Ani-Desk is a streaming-style desktop app for [ani-cli](https://github.com/pystardust/ani-cli) on Linux. It puts a big featured banner, rows of posters, a search page that answers as you type, episode thumbnails and a My list page in front of ani-cli, and plays everything in mpv. It is written in C++ with Qt 6, starts fast, and works the same with a keyboard, a mouse or a gamepad. All the art comes from AniList at full resolution and is cached on disk. Ani-Desk never scrapes anything itself: every search and every stream goes through ani-cli.

| Rows | Search | Episodes |
| --- | --- | --- |
| ![Popular this season and Airing now rows](screenshots/rows.png) | ![Live search results for frieren](screenshots/search.png) | ![The detail page with episode thumbnails](screenshots/detail.png) |

## Install

### Arch Linux

Download `ani-desk-0.1.0-1-x86_64.pkg.tar.zst` from the [latest release](https://github.com/infectedwarelol/Ani-Desk/releases/latest), then install it with ani-cli from the AUR:

```bash
sudo pacman -U ani-desk-0.1.0-1-x86_64.pkg.tar.zst
yay -S ani-cli
```

Or build the package yourself:

```bash
git clone https://github.com/infectedwarelol/Ani-Desk.git ~/Ani-Desk
cd ~/Ani-Desk/packaging/arch
makepkg -si
```

### Debian and Ubuntu

Download `ani-desk_0.1.0_amd64.deb` from the [latest release](https://github.com/infectedwarelol/Ani-Desk/releases/latest), then:

```bash
sudo apt install ./ani-desk_0.1.0_amd64.deb
```

Install ani-cli from its [install guide](https://github.com/pystardust/ani-cli#install), since most Debian and Ubuntu versions don't package it.

Or build the `.deb` yourself:

```bash
git clone https://github.com/infectedwarelol/Ani-Desk.git ~/Ani-Desk
cd ~/Ani-Desk
packaging/debian/build-deb.sh
sudo apt install ./dist/ani-desk_0.1.0_amd64.deb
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

Every install puts `Ani-Desk` and `ani-desk` on your PATH and adds Ani-Desk to your app menu. If ani-cli, mpv or anything else is missing, Ani-Desk opens on a page that says what's missing and the command to install it for your distro.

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

The mouse and scroll wheel work everywhere. Hover a row to get the arrows that scroll it.

## What it does

- **Home.** A featured banner that cycles through trending shows, then Continue watching, Trending now, Popular this season, Airing now, Top rated, Upcoming and genre rows. Rows load as you scroll down to them.
- **Search.** Shows trending titles when the field is empty, then AniList matches as you type. Press Enter to see every source ani-cli finds.
- **Details.** A big backdrop, the poster, score, year, episode count and synopsis, a Back button, Play or Resume, sub or dub, and quality.
- **Episodes.** Every episode as a card with its thumbnail and title when AniList has them, and a plain numbered card when it doesn't.
- **Playback.** Plays in mpv through ani-cli. Ani-Desk follows the position and picks up where you stopped next time. If a source's subtitles are early or late, set **Subtitle timing** in Settings, or press `z` and `x` in mpv. Ani-Desk keeps that offset for the next episodes.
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

Built on [ani-cli](https://github.com/pystardust/ani-cli), [mpv](https://mpv.io), [Qt](https://www.qt.io) and the [AniList API](https://anilist.co). Ani-Desk is not affiliated with any of them.
