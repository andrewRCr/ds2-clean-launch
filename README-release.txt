{name} {version} for Dark Souls II: Scholar of the First Sin

Starts the game straight to its title screen and closes it without a crash: three fixes in one small DLL, each of
which can be switched off.

- Intro skip: the three intro logos (Bandai Namco, FromSoftware, Havok) don't play.
- Offline start: the title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- Clean exit: quitting to the desktop ends cleanly instead of crashing and leaving an error box. It fixes the crash
  that Mod Engine's network block (blockNetworkAccess=1) causes as the game quits, and also ends the game cleanly if
  another mod crashes as it closes (seen with DS2LightingEngine under Proton). A crash during play still shows as a
  crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. For offline play
only: with offline start on, the game never logs in to its server.

REQUIREMENTS
- Dark Souls II: Scholar of the First Sin, the current Steam version. On any other version it changes nothing and says
  so in its log.
- Mod Engine (katalash) 0.1.16, with blockNetworkAccess=1 to keep the game offline.

INSTALL
1. Install Mod Engine: put its dinput8.dll and modengine.ini in the game's Game folder, beside DarkSoulsII.exe.
   Then add these two lines at the end of modengine.ini, which Mod Engine's own copy doesn't have (if the file
   already has an [online] section, set blockNetworkAccess=1 there instead):
     [online]
     blockNetworkAccess=1
2. Copy the two files in this archive's Game folder, version.dll and DS2_CleanLaunch.ini, into the same Game
   folder.
3. Start the game. DS2_CleanLaunch.log, in the Game folder, should say "applied" for each fix.
On Linux or Steam Deck (Proton), also set the game's launch options to:
     WINEDLLOVERRIDES="dinput8,version=n,b" %command%
If another mod's instructions give WINEDLLOVERRIDES="dinput8=n,b", use this line instead: it covers both.

UNINSTALL
Delete version.dll and DS2_CleanLaunch.ini (and DS2_CleanLaunch.log, if there is one) from the Game folder.

SETTINGS (DS2_CleanLaunch.ini, beside version.dll; read when the game starts)
- offline_start=0 turns offline start off.
- skip_logos=0 brings the intro logos back.
- clean_exit=0 turns clean exit off.
- log=0 writes no log. The log is rewritten at each launch.

COMPATIBILITY AND KNOWN ISSUES
- It replaces no game files, so animation, regulation, param and visual mods don't conflict with it. DLL mods that
  Mod Engine chains, and a dxgi.dll renderer, load separately and don't conflict either.
- The Game folder holds one version.dll: a mod that installs its own version.dll there can't be used alongside this
  one.
- If another mod has already changed the same part of the game's code, that fix stays off, and the log says so.
- When clean exit ends another mod's crash, the game closes at once, so its last sound can be cut short.

TESTED
With the Steam version on Windows and on SteamOS (Proton), with Mod Engine 0.1.16.

CREDITS AND LICENSE
Loaded by katalash's Mod Engine. {name} is under the MIT license (LICENSE.txt); the runtime code its compiler links in
comes with its own notices (THIRD-PARTY.md).
Source code: https://github.com/andrewRCr/ds2-clean-launch
