# Changelog

## 1.2 (2027-01-01)

- New, and off by default: `skip_title_prompt=1` goes straight from the title screen to the menu, without waiting for a
  button. If you keep your old settings file, add that line to it.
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
