# DS2 Clean Launch

Dark Souls II: Scholar of the First Sin, started straight to its title screen and closed without a crash. Three small
fixes in one `version.dll`, each switchable in `DS2_CleanLaunch.ini`:

- **Intro skip.** The three intro logos (Bandai Namco, FromSoftware, Havok) don't play: the game opens on its title
  screen.
- **Offline start.** The title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- **Clean exit.** Quitting to the desktop ends cleanly instead of crashing and leaving an error box. It fixes the crash
  that Mod Engine's network block (`blockNetworkAccess=1`) causes as the game quits, and also ends the game cleanly
  if another mod crashes as it closes (seen with DS2LightingEngine under Proton). A crash during play still shows as a
  crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play:
with offline start on, the game never logs in to its server.

## Requirements

- Dark Souls II: Scholar of the First Sin, the current Steam version. The mod finds the game's code by its bytes: on
  another version, a fix whose code is missing or different stays off, and the log says which part and why.
- Windows, or Linux and Steam Deck under Proton.
- Mod Engine 1 (katalash, 0.1.16), with `blockNetworkAccess=1` to keep the game offline.

## Install and remove

From the release zip, `DS2_CleanLaunch_1.0.zip`:

1. Install Mod Engine: put its `dinput8.dll` and `modengine.ini` in the game's `Game` folder, beside
   `DarkSoulsII.exe`. Then add these two lines at the end of `modengine.ini`, which Mod Engine's own copy doesn't have
   (if the file already has an `[online]` section, set `blockNetworkAccess=1` there instead):

       [online]
       blockNetworkAccess=1

2. Copy the two files in the zip's `Game` folder, `version.dll` and `DS2_CleanLaunch.ini`, into the same `Game`
   folder.
3. Start the game. `DS2_CleanLaunch.log`, in the `Game` folder, should say "applied" for each fix.

Under Proton, also set the game's launch options to `WINEDLLOVERRIDES="dinput8,version=n,b" %command%`, so Wine loads
both DLLs from the game folder. If another mod's instructions give `WINEDLLOVERRIDES="dinput8=n,b"`, use this line
instead: it covers both.

To remove it, delete `version.dll` and `DS2_CleanLaunch.ini` (and `DS2_CleanLaunch.log`, if there is one) from
the `Game` folder.

## Settings

`DS2_CleanLaunch.ini`, beside the DLL in the game's `Game` folder, read when the game starts; a missing line uses
its default:

| Setting | Default | |
| --- | --- | --- |
| `offline_start` | 1 | 1 = the title screen skips the game server; 0 = the game's own behavior |
| `skip_logos` | 1 | 1 = no intro logos; 0 = the game's own behavior |
| `clean_exit` | 1 | 1 = quitting to the desktop ends cleanly; 0 = the game's own behavior |
| `log` | 1 | 1 = write `DS2_CleanLaunch.log` beside the DLL, rewritten at each launch; 0 = no log |

## Compatibility and known issues

- It replaces no game files, so animation, regulation, param and visual mods don't conflict with it. DLL mods that Mod
  Engine chains, and a `dxgi.dll` renderer, load separately and don't conflict either.
- The `Game` folder holds one `version.dll`: a mod that installs its own `version.dll` there can't be used alongside
  this one.
- If another mod has already changed the same part of the game's code, that fix stays off, and the log says so.
- When clean exit ends another mod's crash, the game closes at once, so its last sound can be cut short.

## Tested

1.0 was tested with the Steam version on Windows and on SteamOS (Proton), with Mod Engine 0.1.16.

## Build

With llvm-mingw 20261117 (UCRT, `x86_64-w64-mingw32-clang++`), and Wine on Linux:

    python3 build.py <x86_64-w64-mingw32-clang++>
    python3 tests/run.py <x86_64-w64-mingw32-clang++> [--wine <wine>] [--exe <DarkSoulsII.exe>]
    python3 release.py <x86_64-w64-mingw32-clang++> <out dir>

The first builds `version.dll` into `build/`. The second does too, and runs the tests; `--exe` adds the patches checked
against the game's own exe. The third builds the release zip, `DS2_CleanLaunch_1.0.zip`, and checks the DLL against the
build tested in game (1.0: sha256 `02604f01527b45ef…`; the build is reproducible) and the notices in `THIRD-PARTY.md`
against the toolchain's own files.

CI (`.github/workflows/ci.yml`) does both at every push: the tests on Windows, without `--exe`, and the release build
on Linux with the same llvm-mingw, which fails unless the DLL matches.

## License and credits

MIT (`LICENSE`); `src/arc-modkit/` carries its own MIT `LICENSE`. Third-party software is listed in `THIRD-PARTY.md`,
with the notices for the runtime code the compiler links into the DLL; the release ships it.
