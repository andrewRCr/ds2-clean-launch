# DS2 Start & Quit Fixes

Two small fixes for Dark Souls II: Scholar of the First Sin, in one `version.dll`, each switchable in
`DS2_StartQuitFixes.ini`:

- **Offline start.** The title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- **Clean exit.** When the game crashes while quitting, as it does under Proton, it ends cleanly instead of leaving an
  error box that has to be closed by hand.

For offline play. Status: 1.0-rc1, tested in game; not yet released.

## Requirements

- Dark Souls II: Scholar of the First Sin, the current Steam version (exe timestamp `0x6322ef1d`). On any other build
  the DLL changes nothing and says so in its log.
- Mod Engine 1 (0.1.16). The game itself doesn't load `version.dll`; Mod Engine's `dinput8.dll` does.
- Under Proton (Linux, Steam Deck): the launch options must let Wine load both DLLs from the game folder, for example
  `WINEDLLOVERRIDES="dinput8,version=n,b" %command%`.

## Settings

`DS2_StartQuitFixes.ini`, beside the DLL in the game's `Game` folder:

| Setting | Default | |
| --- | --- | --- |
| `offline_start` | 1 | 1 = the title screen skips the game server; 0 = the game's own behaviour |
| `clean_exit` | 1 | 1 = end the game cleanly at the quit crash; 0 = the game's own behaviour |
| `log` | 1 | 1 = write `DS2_StartQuitFixes.log` beside the DLL, rewritten at each launch; 0 = no log |

## How it works

### Offline start

The title screen is a state machine: a list of sub-states, each with a number, a result and a table of which
sub-state each result leads to. On the way to the title menu the game passes through these:

- `0x20`, a Steam check, leads to `0x37` when Steam is fine.
- `0x37`, the user-policy step, reads two flags saved with the game's system data. If the player once declined the
  online terms, it takes its offline branch (result 3), to `0x2a`. If they agreed, it goes on to the server login,
  `0x39` (result 4).
- `0x39`, the login, shows a connecting window. When it fails, it leads to an error window or, for some failures, to
  a two-choice window whose first choice retries the login and whose second goes to `0x2a`.
- `0x2a` is a one-button notice that the game is offline. It leads to `0x47`, the title menu.

The fix changes two bytes of the game's code in memory, in `DllMain`, before any of the game's code runs. Nothing is
written to the save, and without the DLL the game behaves as before.

- At RVA `0xf9077`, the jump after the "declined" test in `0x37`'s update (`74 12`) becomes two no-ops (`90 90`), so
  the step always takes result 3, the offline branch, and never reaches the login.
- At RVA `0xf95a3`, in `0x37`'s transition table, result 3's target `0x2a` becomes `0x47`, so the offline branch goes
  straight to the title menu without the notice.

Each patch is applied only if the bytes around it are exactly as expected. The log says what was applied.

Every way into the login found in the code goes through `0x37` (directly, through `0x38`, or through the retry
choice), so the patch covers launching and quitting to the title alike. The title's other online checks (`0x4e`,
`0x61`) only act when the game is already logged in.

The sub-state numbers and transitions were read from the game's code (its class names, its transition tables and
the function that builds the list). The meaning of each window is inferred from that structure; their text wasn't
read.

### Clean exit

On the tested setup (Proton, with DS2LightingEngine's `dxgi.dll`), quitting the game saves, destroys the game window
and then crashes: an access violation about 250 ms after the window's `WM_DESTROY`, then a second one in the game's
main loop, then an error box. The game has already saved by then: on the measured quit, the save was written 22 s
before and nothing after.

The DLL watches the game's window (class `DarkSouls2`) with a window hook, and does nothing until that window
receives `WM_DESTROY`, which happens only when the game quits. For the next 15 s, a vectored exception handler ends
the process with exit code 0 at the first access violation or other error exception. Before that nothing is caught,
so a crash during play still shows as a crash. If a new game window appears (the quit didn't happen), it stops
waiting.

### Loading

The DLL is a `version.dll` proxy: every one of the system `version.dll`'s 17 functions is passed on to the real one
(`version.def` maps the export names to the forwarding functions). Mod Engine's `dinput8.dll` imports `version.dll`,
so Windows (or Wine, with the override) loads this one from the game folder first.

## Build

With llvm-mingw 20261117 (UCRT, `x86_64-w64-mingw32-clang`):

    x86_64-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -Wl,--no-insert-timestamp \
        -o version.dll src/startquitfixes.c src/version.def

The build is reproducible: 1.0-rc1 gives sha256 `5fdca431476e93d4…`.

## Tested

On Dark Souls II: Scholar of the First Sin (Steam, exe timestamp `0x6322ef1d`) under Proton, with Mod Engine 0.1.16
and DS2LightingEngine, 2026-11-28:

- Clean exit: the three logged quits ended cleanly (exit code 0, no error box), 0.23-0.29 s after the window's
  `WM_DESTROY`.
- Offline start: no connecting wait and no prompt at launch, nor after loading a save and quitting to the title. The
  log showed both patches applied.
- Settings: each switch and `log=0` read correctly.

## License and credits

MIT (`LICENSE`). Third-party software is listed in `THIRD-PARTY.md`.
