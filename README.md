# DS2 Clean Launch

Dark Souls II: Scholar of the First Sin, started straight to its title screen and closed without a crash. Four small
fixes in one small DLL, each switchable in `DS2_CleanLaunch.ini`:

- **Intro skip.** The three intro logos (Bandai Namco, FromSoftware, Havok) don't play: the game opens on its title
  screen.
- **No white flash.** The game's window is black, not white, until the game draws its first picture.
- **Offline start.** The title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- **Clean exit.** Quitting to the desktop ends cleanly instead of crashing and leaving an error box. It fixes the crash
  that Mod Engine's network block (`blockNetworkAccess=1`) causes as the game quits, and also ends the game cleanly
  if another mod crashes as it closes (seen with DS2LightingEngine under Proton). A crash during play still shows as a
  crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. With offline start
on, the default, the game never logs in to its server; to play online, set `offline_start=0`.

## Requirements

- Dark Souls II: Scholar of the First Sin on Steam (not the original Dark Souls II).
- Windows, or Linux and Steam Deck through Proton. The zip includes Ultimate ASI Loader as `winmm.dll`, which loads
  `DS2_CleanLaunch.asi` and any other ASI mods.
- Mod Engine isn't needed, but works alongside.

## Playing online or offline

- With `offline_start` on, the default, the game never logs in to its server.
- To play online, set `offline_start=0` in `DS2_CleanLaunch.ini`. If you use Mod Engine, its network block has to be off
  too (`blockNetworkAccess=0` under `[online]` in `modengine.ini`).
- Stay offline with mods that change gameplay, or with a save edited outside the game: leave `offline_start` on and, if
  you use Mod Engine, keep its network block on (`blockNetworkAccess=1`). Either can get your account a penalty from the
  game's server.
- This mod hasn't been tested with Seamless Co-op.

## Install and remove

1. Extract the zip into the game's folder, the one that holds the `Game` folder (in Steam: right-click the game, Manage,
   Browse local files). The mod's files land in `Game`, beside `DarkSoulsII.exe`.
2. On Linux or Steam Deck, set the game's launch options to `WINEDLLOVERRIDES="winmm=n,b" %command%`, or with Mod Engine
   to `WINEDLLOVERRIDES="dinput8,winmm=n,b" %command%`.
3. Start the game. `DS2_CleanLaunch.log`, in the `Game` folder, should start with this version and today's date, and say
   "applied" for each fix.

**Updating from 1.0:** if you changed `DS2_CleanLaunch.ini`, keep yours when asked to replace it; it still works as it
is. Then delete `version.dll` from the `Game` folder, which 1.1 doesn't use, and on Linux or Steam Deck change the
launch options to the ones above.

**About `winmm.dll`.** `.asi` mods need an ASI loader to start them, and the zip includes one as `winmm.dll` (Ultimate
ASI Loader v10.1.2). One loader starts every `.asi` mod. If your `Game` folder already has Ultimate ASI Loader from
another mod, keep yours and leave ours out, as long as it's version 10.1 or later: this mod has to start before the game
does, which older versions can't do, so replace an older one with ours. If your `winmm.dll` came with a mod that isn't
an `.asi` mod, rename ours to `dinput8.dll`, which works only without Mod Engine, since that is Mod Engine's name. On
Linux or Steam Deck, the launch options name the loader as you installed it. The mod is running if `DS2_CleanLaunch.log`
appears beside it, with today's date, after the game starts.

To remove it, delete `DS2_CleanLaunch.asi`, `DS2_CleanLaunch.ini`, `DS2_CleanLaunch.log`, `DS2_CleanLaunch_README.txt`,
`DS2_CleanLaunch_LICENSE.txt` and `DS2_CleanLaunch_THIRD-PARTY.md` from the `Game` folder, and
`EXTRACT_TO_GAME_FOLDER.txt` from the folder above it. Delete `winmm.dll` and its launch option too, unless another ASI
mod still uses the loader.

## Settings

`DS2_CleanLaunch.ini`, beside the DLL in the game's `Game` folder, read when the game starts; a missing line uses
its default:

| Setting | Default | |
| --- | --- | --- |
| `offline_start` | 1 | 1 = the title screen skips the game server; 0 = the game's own behavior, needed to play online |
| `skip_logos` | 1 | 1 = no intro logos; 0 = the game's own behavior |
| `no_white_flash` | 1 | 1 = the window starts out black; 0 = the game's own behavior (white) |
| `clean_exit` | 1 | 1 = quitting to the desktop ends cleanly; 0 = the game's own behavior |
| `log` | 1 | 1 = write `DS2_CleanLaunch.log` beside the DLL, rewritten at each launch; 0 = no log |

## Compatibility and known issues

- It replaces no game files, so animation, regulation, param and visual mods don't conflict with it. DLL mods that Mod
  Engine chains, and a `dxgi.dll` renderer, load separately and don't conflict either.
- If another mod has already changed the same part of the game's code, that fix stays off, and the log says so.
- When clean exit ends another mod's crash, the game closes at once, so its last sound can be cut short.

## Tested

1.1 was tested with the Steam version on Windows and on SteamOS (Proton): with Mod Engine 0.1.16, with 0.1.13, and
with no other mods.

## Build

With llvm-mingw 20261117 (UCRT, `x86_64-w64-mingw32-clang++`), and Wine on Linux:

    python3 build.py <x86_64-w64-mingw32-clang++>
    python3 tests/run.py <x86_64-w64-mingw32-clang++> [--wine <wine>] [--exe <DarkSoulsII.exe>]
    python3 release.py <x86_64-w64-mingw32-clang++> <out dir> --loader <Ultimate-ASI-Loader-NoPDB_x64.zip>

The first builds `DS2_CleanLaunch.asi` into `build/`; the same compiler gives the same bytes. The second does too, and
runs the tests; `--exe` adds those that check the game's own exe. The third builds the release zip, and stops unless the
DLL is the build tested in game, the loader zip (v10.1.2, from Ultimate ASI Loader's releases) is the one it names, and
the notices in `THIRD-PARTY.md` match their sources.

CI (`.github/workflows/ci.yml`) does both at every push: the tests on Windows, without `--exe`, and the release build on
Linux with the same llvm-mingw.

## License and credits

MIT (`LICENSE`); `src/arc-modkit/` carries its own MIT `LICENSE`. Third-party software is listed in `THIRD-PARTY.md`,
with the notices for the loader and for the runtime code the compiler links into the DLL; the release ships it.
