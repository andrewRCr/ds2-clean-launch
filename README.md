# DS2 Clean Launch

Dark Souls II: Scholar of the First Sin, started straight to its title screen and quit without a crash. Four small
fixes in one `version.dll`, each switchable in `DS2_CleanLaunch.ini`:

- **Intro skip.** The three intro logos (Bandai Namco, FromSoftware, Havok) don't play: the game opens on its title
  screen.
- **Offline start.** The title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- **Quit fix.** With Mod Engine blocking the game's network access (`blockNetworkAccess=1`, which keeps a modded game
  offline), the game crashes as it quits to the desktop, after it has saved: on Windows, an error box. The quit fix
  stops that crash, and changes nothing while the network isn't blocked.
- **Clean exit.** If another mod crashes as the game quits, the game closes without an error box instead. The one case
  seen is with DS2LightingEngine under Proton. A crash during play still shows as a crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play:
with offline start on, the game never logs in to its server.

## Requirements

- Dark Souls II: Scholar of the First Sin (64-bit), the current Steam version (exe timestamp `0x6322ef1d`). On any
  other build the DLL changes nothing and says so in its log.
- Windows, or Linux and Steam Deck under Proton.
- Mod Engine 1 (katalash, 0.1.16), with `blockNetworkAccess=1` to keep the game offline. The game itself doesn't load
  `version.dll`; Mod Engine's `dinput8.dll` does.

## Install and remove

From the release zip, `DS2_CleanLaunch_1.0.zip`:

1. Install Mod Engine: put its `dinput8.dll` and `modengine.ini` in the game's `Game` folder, beside
   `DarkSoulsII.exe`. Then add these two lines at the end of `modengine.ini`, which Mod Engine's own copy doesn't have
   (if the file already has an `[online]` section, set `blockNetworkAccess=1` there instead):

       [online]
       blockNetworkAccess=1

2. Copy the two files in the zip's `Game` folder, `version.dll` and `DS2_CleanLaunch.ini`, into the same `Game`
   folder.
3. Start the game. `DS2_CleanLaunch.log`, in the `Game` folder, should say "applied" for offline start, the logo
   skip and the quit fix, then "clean exit: watching the game's window".

Under Proton, also set the game's launch options to `WINEDLLOVERRIDES="dinput8,version=n,b" %command%`, so Wine loads
both DLLs from the game folder. If another mod's instructions give `WINEDLLOVERRIDES="dinput8=n,b"` (Guard Parry's do),
use this line instead: it covers both.

To remove it, delete `version.dll` and `DS2_CleanLaunch.ini` (and `DS2_CleanLaunch.log`, if there is one) from
the `Game` folder.

## Settings

`DS2_CleanLaunch.ini`, beside the DLL in the game's `Game` folder, read when the game starts; a missing line uses
its default:

| Setting | Default | |
| --- | --- | --- |
| `offline_start` | 1 | 1 = the title screen skips the game server; 0 = the game's own behaviour |
| `skip_logos` | 1 | 1 = each intro logo ends as it starts, as when skipped with a button; 0 = the game's own behaviour |
| `quit_fix` | 1 | 1 = at exit, the game's network session manager leaves out of its delete a part whose memory the game has already freed; 0 = the game's own behaviour |
| `clean_exit` | 1 | 1 = a system error in the 15 s after the game's window closes ends the game with exit code 0; 0 = the game's own behaviour |
| `log` | 1 | 1 = write `DS2_CleanLaunch.log` beside the DLL, rewritten at each launch; 0 = no log |

## Tested and known issues

1.0 was tested in game on the Steam version on Windows, with Mod Engine 0.1.16 and Guard Parry, and under Proton
(SteamOS), with Mod Engine 0.1.16, DS2LightingEngine and Guard Parry: no intro logos or prompt at launch, and quits to
the desktop with no error box. On Windows the quit fix alone did that, with clean exit off; under Proton clean exit
ended DS2LightingEngine's crash.

- When clean exit acts, it ends the game at once, so the quit's last sound can be cut short.
- The `Game` folder holds one `version.dll`: a mod that installs its own `version.dll` there can't be used alongside
  this one.
- Before changing anything, it checks that the game code it patches is the game's own. If another mod has changed the
  same place, it leaves it alone and says so in its log.

## Build

With llvm-mingw 20261117 (UCRT, `x86_64-w64-mingw32-clang++`), and Wine on Linux:

    python3 tests/run.py <x86_64-w64-mingw32-clang++> [--wine <wine>] [--exe <DarkSoulsII.exe>]
    python3 release.py <x86_64-w64-mingw32-clang++> <out dir>

The first builds `version.dll` into `build/` and runs the tests; `--exe` adds the patches checked against the game's
own exe. The second builds the release zip, `DS2_CleanLaunch_1.0.zip`, and checks the DLL against the build tested
in game (1.0: sha256 `1fd58c79323a107a…`; the build is reproducible) and the notices in `THIRD-PARTY.md` against the
toolchain's own files.

CI (`.github/workflows/ci.yml`) does both at every push: the tests on Windows, without `--exe`, and the release build
on Linux with the same llvm-mingw, which fails unless the DLL matches.

## License and credits

MIT (`LICENSE`); `src/modkit/` carries its own MIT `LICENSE`. Third-party software is listed in `THIRD-PARTY.md`,
with the notices for the runtime code the compiler links into the DLL; the release ships it.
