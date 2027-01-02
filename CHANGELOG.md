# Changelog

## 1.2.1 (2027-01-01)

- Fixed: some editions of the game still opened with a copyright warning in Japanese. `skip_logos` now skips it too.

## 1.2 (2027-01-01)

- New: the title screen goes straight to the menu, without waiting for a button. To turn that off, set
  `skip_title_prompt=0`. If you keep your old settings file, add that line to it.
- Offline start now also blocks the game's own connections. Steam and other mods keep theirs.
- Fixed: an intro logo could flash for a moment as the game started.

## 1.1 (2026-12-31)

- Mod Engine is now optional, and 0.1.13, which some overhauls include, works too. 1.0 only worked with 0.1.16;
  without it, it did nothing and didn't say so.
- No more white flash when the game's window opens.
- The mod is now an `.asi`, and comes with the loader it needs, Ultimate ASI Loader, as `winmm.dll`. If you're
  updating, delete the old `version.dll`, and update your launch options on Linux or Steam Deck.
- The zip now extracts straight into the game's folder.

## 1.0 (2026-12-02)

- First release: no intro logos, no server connection or retry prompt at the title screen, and no crash or error box
  when quitting to the desktop.
