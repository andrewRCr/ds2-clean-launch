{name} {version} for Dark Souls II: Scholar of the First Sin

Takes the game straight to its title screen, and closes it without a crash.

- Skips the intro logos.
- Removes the white flash when the game's window opens.
- Starts offline and stays offline, so there's no waiting on a connection and no retry prompt.
- Quits cleanly, without the crash and error box that Mod Engine's network block can cause, or that another mod
  can (DS2LightingEngine on Linux, for one).
- Can go straight from the title screen to the menu, without waiting for a button. This one is off by default.

You can turn each of these on or off. No game files are replaced, and your save isn't touched.

INSTALL
You need the Steam version of Scholar of the First Sin (not the original Dark Souls II), on Windows, or on Linux or
Steam Deck through Proton. Mod Engine is optional.

1. Extract the zip into the game's folder, so that its Game folder merges with the game's. In Steam, right-click the
   game and choose Manage, then Browse local files, to find it.
2. On Linux or Steam Deck, set the game's launch options to WINEDLLOVERRIDES="winmm=n,b" %command%. If you use Mod
   Engine, make that WINEDLLOVERRIDES="dinput8,winmm=n,b" %command%.

To check that it's working, start the game, then look in the Game folder for DS2_CleanLaunch.log. It should say
"applied" for each setting that's on.

Already have a winmm.dll, or an ASI loader? The included winmm.dll is Ultimate ASI Loader, which starts this
mod. If another mod already gave you that loader, you only need one copy: keep the newer one (it has to be 10.1 or
later). If your winmm.dll is something else, keep it and rename the included one to dinput8.dll, as long as you don't
already have a dinput8.dll (Mod Engine comes with one). On Linux, use the second launch option.

UPDATING
Extract the new zip over the old version, keeping your DS2_CleanLaunch.ini if you've changed it.

From 1.0, also delete version.dll from the Game folder and, on Linux or Steam Deck, update your launch options.

PLAYING ONLINE
By default, the game never logs in to its server, and its own connections are blocked. Steam and other mods keep theirs.
To play online, set offline_start=0 in DS2_CleanLaunch.ini. If you use Mod Engine, also set blockNetworkAccess=0 in
modengine.ini.

If you use gameplay mods or an edited save, leave offline start on. Going online with either can get your account
penalized.

Seamless Co-op works alongside it, with offline start left on. That was tested with 1.1 on Windows, up to opening a
session, but not with a second player.

SETTINGS
Everything is on by default except skip_title_prompt. To change a setting, set it to 1 (on) or 0 (off) in
DS2_CleanLaunch.ini and restart the game.

COMPATIBILITY
It should get along with nearly any other mod, including those loaded by Mod Engine and dxgi.dll renderers. If
another mod has already changed the same bit of the game's code, that fix is skipped and the log says so. Clean exit
only steps in while the game is closing, so a crash during play still shows up as one.

UNINSTALL
Delete the DS2_CleanLaunch files from the Game folder. If no other mod needs them, remove winmm.dll and the
launch options too.

TESTED
1.2 was tested on Windows and SteamOS with the Steam version of the game: with Mod Engine 0.1.16, and with no other
mods. 1.1 was also tested with Mod Engine 0.1.13.

CREDITS AND LICENSE
Loaded by Ultimate ASI Loader (ThirteenAG, MIT), included as winmm.dll. {name} is under the MIT license
(DS2_CleanLaunch_LICENSE.txt); the loader's license and the notices for the runtime code its compiler links in are in
DS2_CleanLaunch_THIRD-PARTY.md.
Source code: https://github.com/andrewRCr/ds2-clean-launch
