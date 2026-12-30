# Changelog

## 1.1 (2026-12-30)

- Fixed: the mod now loads with Mod Engine 0.1.16, with 0.1.13, and without Mod Engine. 1.0 needed 0.1.16; with 0.1.13,
  which some overhauls include, or with no Mod Engine, it did nothing and left no log, so the game could still crash when
  quitting.
- Changed: it is now `DS2_CleanLaunch.asi`, loaded by Ultimate ASI Loader, which comes in the zip as `winmm.dll`. To
  update, extract the zip into the game's folder, then delete the old `version.dll` from the `Game` folder. On Linux or
  Steam Deck, also change the launch options to `WINEDLLOVERRIDES="dinput8,winmm=n,b" %command%` (`winmm=n,b` without
  Mod Engine). Your `DS2_CleanLaunch.ini` still works as it is.
- Changed: Mod Engine is no longer needed. If you turn `offline_start` off, keep its network block
  (`blockNetworkAccess=1`) to stay offline.
- Changed: the zip extracts straight into the game's folder, with no files to copy out of it.
- Added: if 1.0's `version.dll` is still in the `Game` folder, the log says to delete it.

## 1.0 (2026-12-02)

- First release: no intro logos, no server connection or retry prompt at the title screen, and no crash or error box
  when quitting to the desktop.
