{name} {version} for Dark Souls II: Scholar of the First Sin

Starts the game straight to its title screen and quits it without a crash: four fixes in one small DLL, each of
which can be switched off.

- Intro skip: the three intro logos (Bandai Namco, FromSoftware, Havok) don't play.
- Offline start: the title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- Quit fix: with Mod Engine blocking the game's network access (blockNetworkAccess=1, which keeps a modded game
  offline), the game crashes as it quits to the desktop, after it has saved: on Windows, an error box. The quit fix
  stops that crash, and changes nothing while the network isn't blocked.
- Clean exit: if another mod crashes as the game quits, the game closes without an error box instead. The one case
  seen is with DS2LightingEngine under Proton. A crash during play still shows as a crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play
only: with offline start on, the game never logs in to its server.

REQUIREMENTS
- Dark Souls II: Scholar of the First Sin (64-bit), the current Steam version. On any other version the DLL changes
  nothing and says so in its log.
- Mod Engine (katalash) 0.1.16. The game doesn't load version.dll itself; Mod Engine's dinput8.dll does.
- Offline play. Mod Engine's blockNetworkAccess=1 keeps the game offline; leave it on.

INSTALL
1. Install Mod Engine: put its dinput8.dll and modengine.ini in the game's Game folder, beside DarkSoulsII.exe.
   Then add these two lines at the end of modengine.ini, which Mod Engine's own copy doesn't have (if the file
   already has an [online] section, set blockNetworkAccess=1 there instead):
     [online]
     blockNetworkAccess=1
2. Copy the two files in this archive's Game folder, version.dll and DS2_CleanLaunch.ini, into the same Game
   folder.
3. Start the game. DS2_CleanLaunch.log, in the Game folder, should say "applied" for offline start, the logo skip
   and the quit fix, then "clean exit: watching the game's window".
On Linux or Steam Deck (Proton), also set the game's launch options to:
     WINEDLLOVERRIDES="dinput8,version=n,b" %command%
If another mod's instructions give WINEDLLOVERRIDES="dinput8=n,b" (Guard Parry's do), use this line instead: it
covers both.

UNINSTALL
Delete version.dll and DS2_CleanLaunch.ini (and DS2_CleanLaunch.log, if there is one) from the Game folder.

SETTINGS (DS2_CleanLaunch.ini, beside version.dll; read when the game starts)
- offline_start=0 turns offline start off: the title screen goes back to the game's own behaviour.
- skip_logos=0 brings the intro logos back.
- quit_fix=0 turns the quit fix off.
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
- When clean exit acts, it ends the game at once, so the quit's last sound can be cut short.

TESTED
In game on Windows, with Mod Engine 0.1.16 and Guard Parry, and under Proton (Steam on Linux), with Mod Engine 0.1.16,
DS2LightingEngine and Guard Parry: no intro logos or prompt at launch, and quits to the desktop with no error box.

CREDITS AND LICENSE
Loaded by katalash's Mod Engine. {name} is under the MIT license (LICENSE.txt); the runtime code its compiler links in
comes with its own notices (THIRD-PARTY.md).
