{name} {version} for Dark Souls II: Scholar of the First Sin

Starts the game straight to its title screen and closes it without a crash: four fixes in one small DLL, each of
which can be switched off.

- Intro skip: the three intro logos (Bandai Namco, FromSoftware, Havok) don't play.
- No white flash: the game's window is black, not white, until the game draws its first picture.
- Offline start: the title screen no longer tries the game server, so there is no connecting wait and no retry
  prompt, at launch or after quitting to the title.
- Clean exit: quitting to the desktop ends cleanly instead of crashing and leaving an error box. It fixes the crash
  that Mod Engine's network block (blockNetworkAccess=1) causes as the game quits, and also ends the game cleanly if
  another mod crashes as it closes (seen with DS2LightingEngine under Proton). A crash during play still shows as a
  crash.

It replaces no game files and writes nothing to your save; remove it and the game behaves as before. With offline
start on, the default, the game never logs in to its server; to play online, set offline_start=0.

REQUIREMENTS
- Dark Souls II: Scholar of the First Sin on Steam (not the original Dark Souls II).
- Windows, or Linux and Steam Deck through Proton.
- Mod Engine isn't needed, but works alongside.

PLAYING ONLINE OR OFFLINE
- With offline_start on, the default, the game never logs in to its server.
- To play online, set offline_start=0 in DS2_CleanLaunch.ini. If you use Mod Engine, its network block has to be off too
  (blockNetworkAccess=0 under [online] in modengine.ini).
- Stay offline with mods that change gameplay, or with a save edited outside the game: leave offline_start on and, if
  you use Mod Engine, keep its network block on (blockNetworkAccess=1). Either can get your account a penalty from the
  game's server.
- This mod hasn't been tested with Seamless Co-op.

INSTALL
1. Extract the zip into the game's folder, the one that holds the Game folder (in Steam: right-click the game, Manage,
   Browse local files). The mod's files land in Game, beside DarkSoulsII.exe.
2. On Linux or Steam Deck (Proton), set the game's launch options to:
     WINEDLLOVERRIDES="winmm=n,b" %command%
   or, with Mod Engine, to:
     WINEDLLOVERRIDES="dinput8,winmm=n,b" %command%
3. Start the game. DS2_CleanLaunch.log, in the Game folder, should start with this version and today's date, and say
   "applied" for each fix.

UPDATING FROM 1.0
If you changed DS2_CleanLaunch.ini, keep yours when asked to replace it; it still works as it is. Then delete
version.dll from the Game folder, which {version} doesn't use, and on Linux or Steam Deck change the launch options to
the ones above.

ABOUT WINMM.DLL
.asi mods need an ASI loader to start them, and the zip includes one as winmm.dll (Ultimate ASI Loader v10.1.2). One
loader starts every .asi mod. If your Game folder already has Ultimate ASI Loader from another mod, keep yours and leave
ours out, as long as it's version 10.1 or later: this mod has to start before the game does, which older versions can't
do, so replace an older one with ours. If your winmm.dll came with a mod that isn't an .asi mod, rename ours to
dinput8.dll, which works only without Mod Engine, since that is Mod Engine's name. On Linux or Steam Deck, the launch
options name the loader as you installed it. The mod is running if DS2_CleanLaunch.log appears beside it, with today's
date, after the game starts.

UNINSTALL
Delete these from the Game folder: DS2_CleanLaunch.asi, DS2_CleanLaunch.ini, DS2_CleanLaunch.log,
DS2_CleanLaunch_README.txt, DS2_CleanLaunch_LICENSE.txt and DS2_CleanLaunch_THIRD-PARTY.md; and
EXTRACT_TO_GAME_FOLDER.txt from the folder above it. Delete winmm.dll and its launch option too, unless another ASI mod
still uses the loader.

SETTINGS (DS2_CleanLaunch.ini, beside DS2_CleanLaunch.asi; read when the game starts)
- offline_start=0 turns offline start off, which playing online needs.
- skip_logos=0 brings the intro logos back.
- no_white_flash=0 leaves the window white until the first picture.
- clean_exit=0 turns clean exit off.
- log=0 writes no log. The log is rewritten at each launch.

COMPATIBILITY AND KNOWN ISSUES
- It replaces no game files, so animation, regulation, param and visual mods don't conflict with it. DLL mods that
  Mod Engine chains, and a dxgi.dll renderer, load separately and don't conflict either.
- If another mod has already changed the same part of the game's code, that fix stays off, and the log says so.
- When clean exit ends another mod's crash, the game closes at once, so its last sound can be cut short.

TESTED
1.1 was tested with the Steam version on Windows and on SteamOS (Proton): with Mod Engine 0.1.16, with 0.1.13, and
with no other mods.

CREDITS AND LICENSE
Loaded by Ultimate ASI Loader (ThirteenAG, MIT), included as winmm.dll. {name} is under the MIT license
(DS2_CleanLaunch_LICENSE.txt); the loader's license and the notices for the runtime code its compiler links in are in
DS2_CleanLaunch_THIRD-PARTY.md.
Source code: https://github.com/andrewRCr/ds2-clean-launch
