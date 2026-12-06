# Changelog

## 1.0.0 (beta)

First public release.

- Runs SimCity 4 Deluxe 1.1.641 at your desktop resolution and refresh rate
  (e.g. 1920×1080 at 165 Hz) in a **borderless window** (default).
  Alt-tab is instant and no longer leaves white textures or smeared images.
- `Mode=fullscreen` keeps the game's own exclusive fullscreen, with any
  resolution and refresh rate set in `sc4panorama.ini`.
- No shortcut or launcher editing: the display options are added to the
  game's command line automatically.
- Ships as a single `dsound.dll`. Game files, saves and Windows settings
  are never changed. The mod switches itself off on other game versions.
- One zip: drag its `Apps` folder into the game folder. No installer scripts.

Tested on the GOG version, Windows 11, 1920×1080 at 165 Hz.
