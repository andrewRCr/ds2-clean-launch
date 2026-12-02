{name} {version} for Dark Souls II: Scholar of the First Sin

Two fixes in one small DLL, each of which can be switched off:

- Offline start: the title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- Clean exit: when the game crashes while quitting, as it does under Proton, it ends cleanly instead of leaving an
  error box that has to be closed by hand. A crash during play still shows as a crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play
only: with offline start on, the game never logs in to its server.

REQUIREMENTS
- Dark Souls II: Scholar of the First Sin (64-bit), the current Steam version. On any other version the DLL changes
  nothing and says so in its log.
- Mod Engine (katalash) 0.1.16. The game doesn't load version.dll itself; Mod Engine's dinput8.dll does.
- Offline play. Mod Engine's blockNetworkAccess=1 keeps the game offline; leave it on.

INSTALL
1. Install Mod Engine: put its dinput8.dll and modengine.ini in the game's Game folder, beside DarkSoulsII.exe, and
   in modengine.ini set blockNetworkAccess=1.
2. Copy the two files in this archive's Game folder, version.dll and DS2_StartQuitFixes.ini, into the same Game
   folder.
3. Start the game. DS2_StartQuitFixes.log, in the Game folder, should say "offline start: no server login applied; no
   offline notice applied" and "clean exit: watching the game's window".
On Linux or Steam Deck (Proton), also set the game's launch options to:
     WINEDLLOVERRIDES="dinput8,version=n,b" %command%
If another mod's instructions give WINEDLLOVERRIDES="dinput8=n,b" (Guard Parry's do), use this line instead: it
covers both.

UNINSTALL
Delete version.dll and DS2_StartQuitFixes.ini (and DS2_StartQuitFixes.log, if there is one) from the Game folder.

SETTINGS (DS2_StartQuitFixes.ini, beside version.dll; read when the game starts)
- offline_start=0 turns offline start off: the title screen goes back to the game's own behaviour.
- clean_exit=0 turns clean exit off.
- log=0 writes no log. The log is rewritten at each launch.

COMPATIBILITY
- It replaces no game files, so animation, regulation and param, and texture or other visual mods don't conflict with
  it.
- The Game folder holds one version.dll: a mod that installs its own version.dll there can't be used alongside this
  one.
- DLL mods that Mod Engine chains, such as Guard Parry, and a dxgi.dll renderer such as DS2LightingEngine load
  separately and don't conflict.
- Before changing anything, it checks that the game code it patches is the game's own. If another mod has changed the
  same place, it leaves it alone and says so in its log.

TESTED
In game under Proton (Steam on Linux), with Mod Engine 0.1.16 and DS2LightingEngine: no prompt at launch or after
quitting to the title, and quits to the desktop that end cleanly. Not yet tested on Windows.

CREDITS AND LICENSE
Loaded by katalash's Mod Engine. {name} is under the MIT license (LICENSE.txt); the runtime code its compiler links in
comes with its own notices (THIRD-PARTY.md).
