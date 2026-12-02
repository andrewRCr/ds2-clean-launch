# DS2 Start & Quit Fixes

Two small fixes for Dark Souls II: Scholar of the First Sin, in one `version.dll`, each switchable in
`DS2_StartQuitFixes.ini`:

- **Offline start.** The title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- **Clean exit.** When the game crashes while quitting, as it does under Proton, it ends cleanly instead of leaving an
  error box that has to be closed by hand. A crash during play still shows as a crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play:
with offline start on, the game never logs in to its server.

## Requirements

- Dark Souls II: Scholar of the First Sin (64-bit), the current Steam version (exe timestamp `0x6322ef1d`). On any
  other build the DLL changes nothing and says so in its log.
- Windows, or Linux and Steam Deck under Proton.
- Mod Engine 1 (katalash, 0.1.16), with `blockNetworkAccess=1` to keep the game offline. The game itself doesn't load
  `version.dll`; Mod Engine's `dinput8.dll` does.

## Install and remove

From the release zip, `DS2_StartQuitFixes_1.0.zip`:

1. Install Mod Engine: put its `dinput8.dll` and `modengine.ini` in the game's `Game` folder, beside
   `DarkSoulsII.exe`, and in `modengine.ini` set `blockNetworkAccess=1`.
2. Copy the two files in the zip's `Game` folder, `version.dll` and `DS2_StartQuitFixes.ini`, into the same `Game`
   folder.
3. Start the game. `DS2_StartQuitFixes.log`, in the `Game` folder, should say "offline start: no server login
   applied; no offline notice applied" and "clean exit: watching the game's window".

Under Proton, also set the game's launch options to `WINEDLLOVERRIDES="dinput8,version=n,b" %command%`, so Wine loads
both DLLs from the game folder. If another mod's instructions give `WINEDLLOVERRIDES="dinput8=n,b"` (Guard Parry's do),
use this line instead: it covers both.

To remove it, delete `version.dll` and `DS2_StartQuitFixes.ini` (and `DS2_StartQuitFixes.log`, if there is one) from
the `Game` folder.

## Settings

`DS2_StartQuitFixes.ini`, beside the DLL in the game's `Game` folder, read when the game starts; a missing line uses
its default:

| Setting | Default | |
| --- | --- | --- |
| `offline_start` | 1 | 1 = the title screen skips the game server; 0 = the game's own behaviour |
| `clean_exit` | 1 | 1 = end the game cleanly at the quit crash; 0 = the game's own behaviour |
| `log` | 1 | 1 = write `DS2_StartQuitFixes.log` beside the DLL, rewritten at each launch; 0 = no log |

## Tested and known issues

1.0 was tested in game on the Steam version under Proton (SteamOS), with Mod Engine 0.1.16 and DS2LightingEngine,
alongside Guard Parry: no prompt at launch or after quitting to the title, and quits to the desktop that end cleanly.

- Not yet tested on Windows. Whether the quit crashes there isn't known; clean exit does nothing unless it does.
- The `Game` folder holds one `version.dll`: a mod that installs its own `version.dll` there can't be used alongside
  this one.
- Before changing anything, it checks that the game code it patches is the game's own. If another mod has changed the
  same place, it leaves it alone and says so in its log.

## Build

With llvm-mingw 20261117 (UCRT, `x86_64-w64-mingw32-clang++`), and Wine on Linux:

    python3 tests/run.py <x86_64-w64-mingw32-clang++> [--wine <wine>] [--exe <DarkSoulsII.exe>]
    python3 release.py <x86_64-w64-mingw32-clang++> <out dir>

The first builds `version.dll` into `build/` and runs the tests; `--exe` adds the patches checked against the game's
own exe. The second builds the release zip, `DS2_StartQuitFixes_1.0.zip`, and checks the DLL against the build tested
in game (1.0: sha256 `e2c8d7aa046cdef5…`; the build is reproducible) and the notices in `THIRD-PARTY.md` against the
toolchain's own files.

CI (`.github/workflows/ci.yml`) does both at every push: the tests on Windows, without `--exe`, and the release build
on Linux with the same llvm-mingw, which fails unless the DLL matches.

## License and credits

MIT (`LICENSE`); `src/modkit/` carries its own MIT `LICENSE`. Third-party software is listed in `THIRD-PARTY.md`,
with the notices for the runtime code the compiler links into the DLL; the release ships it.
