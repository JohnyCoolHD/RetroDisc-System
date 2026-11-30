# RetroDisc

Plug 'n' play for portable Windows games on Linux.

RetroDisc is a small launcher that starts Windows games from a USB drive, SSD, HDD, SD card or any other storage using Wine or Proton.

The idea is simple: the game is the disc, your data is the memory card.

## What it does

- Starts a game directly from its release folder, no installation needed.
- Treats the game files as read-only. Everything the game writes goes into a separate writable layer (`fuse-overlayfs`).
- Stores saves, config, registry changes and the Wine/Proton prefix outside the release, so they survive between launches.
- Optionally ships a preconfigured prefix with the release.

## Disc and memory card

Because the game and its writable data are strictly separated, you can use them like a console:

- **Game as a disc:** The release can live on read-only media. A write-protected USB stick or SD card, a read-only mounted drive or an ISO all work,
  because the game never writes into its own folder. CDs, DVDs and Blu-rays work in principle too, but they are slow and noisy to read from, so in most cases they are not recommended.
  A fast flash drive or SSD is the better choice.
- **Data as a memory card:** With `--datapath <dir>` all persistent data (saves, prefix, runtime changes) goes to the directory you choose. Point it at a separate USB stick or SD card and you have a memory card:
  plug it in, play, take it to another machine with the same game and continue where you stopped.
- **Several cards per game:** Use a different `--datapath` for each player or each playthrough, so every card has its own saves.
- **Shared card for several games:** Keep one card per person and use it with different discs.

Without `--datapath`, persistent data goes to `~/Games/RetroDisc/<gameId>/` on the local drive.

## What else you can do with it

- Carry a game on a drive and play it on any compatible Linux machine.
- Keep the release untouched, so it stays archive-friendly and easy to copy.
- Choose Wine or Proton per game.
- Build your own console-like setup around it, for example a launcher that mounts discs and memory cards and calls RetroDisc.

## Release layout

```text
Game/
├── RetroDisc        launcher
├── manifest.json    game name and executable
├── config.json      optional, runtime settings
├── gamedata/        original game files (read-only)
└── prefix/          optional, bundled prefix
    └── pfx/
```

## Usage

```bash
./RetroDisc
./RetroDisc --datapath /path/to/memory-card
./RetroDisc --runtime proton --runtime-version GE-Proton9-27 --no-discord
./RetroDisc --dry-run --args "-windowed"
```

### Options

The command line overrides `config.json`, which overrides `manifest.json`. Options can be written as `--option value` or `--option=value`.

| Option | Description |
| --- | --- |
| `--datapath <dir>` | Store all persistent data in `<dir>` instead of `~/Games/RetroDisc/<gameId>/`. |
| `--runtime <wine\|proton>` | Select the runtime. |
| `--runtime-path <path>` | Use the runtime at `<path>`. Proton: the `proton` script or its directory. Wine: the `wine` binary or a runtime directory containing `bin/wine`. |
| `--runtime-version <version>` | Select a specific runtime version. Proton: the directory name, e.g. `GE-Proton9-27` (searched in Steam's `compatibilitytools.d` and `steamapps/common`). Wine: searched in `~/.RetroDisc/runtime/wine/<version>`, Lutris and Bottles runner folders; the `wine` from `PATH` is used if its version matches. |
| `--prefix <dir>` | Use `<dir>` directly as the Wine prefix (see below). |
| `--args <args>` | Extra arguments for the game, appended to those from `config.json`. Quotes are supported: `--args "-windowed 'My Profile'"`. |
| `--env <KEY=VALUE>` | Set an environment variable. Can be repeated. Variables owned by RetroDisc (e.g. `WINEPREFIX`) are ignored. |
| `--verbose` | More detailed logs. |
| `--quiet` | Suppress RetroDisc's console output (errors stay) and Wine's debug output (`WINEDEBUG=-all`, unless you set `WINEDEBUG`). |
| `--no-discord` | Disable Discord Rich Presence. |
| `--dry-run` | Print the effective configuration and the command that would be executed. Nothing is created, mounted, initialized or started. Exit code 1 if problems were found. |
| `--help` | Show all options. |
| `--version` | Show the RetroDisc version. |

`--verbose` and `--quiet` cannot be combined.

### Custom prefix (`--prefix`)

By default RetroDisc builds the prefix from a shared base prefix plus a small per-game delta (overlay). `--prefix <dir>` bypasses that: the directory is used **directly** as the prefix. Everything the game writes to the prefix goes into `<dir>`, and nothing is stored in `<datapath>/prefix`. The game files and `--datapath` are not affected.

- Wine: `<dir>` is the prefix. It is initialized with `wineboot` if it does not exist yet.
- Proton: `<dir>` is the compat-data directory (it contains `pfx/`). An empty directory is initialized by Proton on the first launch. A plain Wine prefix is rejected.
- RetroDisc does not rewrite the user profiles of a custom prefix.

## Requirements

Wine or Proton, `fuse-overlayfs`, `fuse3` and `util-linux`.

## Build

Requires: C++20 compiler, CMake, `nlohmann-json`, `fuse-overlayfs`, `findmnt`, `curl`, `tar`, `zstd`, and `readelf`.

### Compiling (x86-64-v1)

To build RetroDisc for the original x86-64 baseline, use the included build script:

```bash
chmod +x build.sh
./build.sh
```

The script automatically downloads generic x86-64 runtime packages, prepares an isolated sysroot, configures the compiler and linker, and builds the executable.

This avoids accidentally linking against optimized system libraries on distributions such as CachyOS.

The resulting executable is:

```text
build-v1/RetroDisc
```

The script also verifies the executable's ISA requirements using `readelf` and aborts if a higher x86-64 ISA level is detected.

The resulting binary targets x86-64-v1 and is suitable for older x86-64 processors, provided the target system supplies compatible runtime dependencies.


## License

GPL-3.0, see [LICENSE](./LICENSE).
