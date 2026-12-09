<div align="center">

<img src="assets/banner.svg" alt="SC4 Panorama" width="100%"/>

# SC4 Panorama

**SimCity 4 Deluxe (v1.1.641) at your monitor's native resolution and refresh rate.**<br/>
1080p at 165 Hz, 1440p at 144 Hz, 4K, ultrawide. Borderless, alt-tab friendly, no shortcut editing.

<p>
  <img alt="Status" src="https://img.shields.io/badge/status-beta-orange?style=for-the-badge"/>
  <img alt="Game version" src="https://img.shields.io/badge/SimCity%204-1.1.641-3b82f6?style=for-the-badge"/>
  <img alt="Platform" src="https://img.shields.io/badge/Windows-x86%20(32--bit)-0ea5e9?style=for-the-badge&logo=windows&logoColor=white"/>
  <img alt="License" src="https://img.shields.io/badge/license-MIT-22c55e?style=for-the-badge"/>
  <a href="https://www.moddb.com/mods/sc4-panorama"><img alt="ModDB" src="https://img.shields.io/badge/ModDB-SC4%20Panorama-c8102e?style=for-the-badge"/></a>
  <a href="https://www.nexusmods.com/simcity4/mods/1"><img alt="Nexus Mods" src="https://img.shields.io/badge/Nexus%20Mods-SC4%20Panorama-da8e35?style=for-the-badge"/></a>
</p>

[Features](#-features) · [Install](#-install) · [Settings](#%EF%B8%8F-settings) · [CRT filter](#-crt-filter) · [Why borderless?](#-why-borderless) · [How it works](#-how-it-works) · [Troubleshooting](#-troubleshooting) · [Known issues](#%EF%B8%8F-known-issues) · [Building](#%EF%B8%8F-building)

</div>

---

## ✨ Features

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>🖥️ Native resolution</h3>
      The game normally tops out at 1600×1200. SC4 Panorama runs it at your desktop resolution: 1920×1080, 2560×1440, 3440×1440, 3840×2160… In fullscreen mode you can pick any size yourself.
    </td>
    <td width="50%" valign="top">
      <h3>⚡ High refresh rate, painless alt-tab</h3>
      Runs in a borderless window at your desktop's refresh rate (144, 165, 240 Hz…) and 32-bit color. Alt-tab is instant and doesn't break the graphics. <a href="#-why-borderless">Why borderless?</a>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <h3>🎮 Just press Play</h3>
      No shortcut editing, no launch options. It works from GOG Galaxy, Steam or a desktop shortcut.
    </td>
    <td width="50%" valign="top">
      <h3>🛡️ Leaves the game alone</h3>
      The game executable, the .dat files and your cities stay untouched. On any game version other than 1.1.641 the mod switches itself off.
    </td>
  </tr>
  <tr>
    <td colspan="2" valign="top">
      <h3>📺 Optional CRT filter</h3>
      The look of a 2003 tube monitor: scanlines, a color stripe mask and darker corners. Off by default; press <kbd>Ctrl</kbd>+<kbd>F11</kbd> in game. <a href="#-crt-filter">Details</a>
    </td>
  </tr>
</table>

> [!NOTE]
> A higher refresh rate makes the mouse, scrolling and animations smoother. SimCity 4 has no fixed frame rate and only redraws what changes, so a big city won't show a constant 165 FPS. Simulation speed doesn't change.

> [!WARNING]
> **Beta.** So far tested on the GOG version, Windows 11, 1920×1080 at 165 Hz. Other setups should work but haven't been confirmed yet. Reports are welcome.

## 📦 Install

Download the zip from the [latest release](https://github.com/Kuy4sh/sc4-widescreen/releases/latest) from [ModDB](https://www.moddb.com/mods/sc4-panorama) or [Nexus Mods](https://www.nexusmods.com/simcity4/mods/1), or [build it yourself](#%EF%B8%8F-building). It contains `README.txt`, `LICENSE.txt` and an **`Apps`** folder with two files: `dsound.dll` and `sc4panorama.ini`.

1. Drag the `Apps` folder into your game folder and let Windows merge it:
   - GOG: `...\SimCity 4 Deluxe Edition\`
   - Steam: `...\steamapps\common\SimCity 4 Deluxe\`

   Or copy the two files by hand into the game's `Apps` folder, next to `SimCity 4.exe`. Nothing goes anywhere else.
2. Start the game as usual.

**Uninstall:** delete `dsound.dll`, `sc4panorama.ini` and `sc4panorama.log` (if present) from the `Apps` folder.

## ⚙️ Settings

Open `Apps\sc4panorama.ini` in Notepad, change a value, save, and restart the game.

```ini
[Display]
Mode=borderless     ; or fullscreen
Width=auto          ; fullscreen only: e.g. 1920, 2560, 3440, 3840
Height=auto         ; fullscreen only: e.g. 1080, 1440, 2160
RefreshRate=auto    ; fullscreen only: e.g. 60, 120, 144, 165, 240

[CRT]
Filter=0            ; 1 = old tube monitor look, borderless only (in game: Ctrl+F11)
Scanlines=15        ; 0..100
Mask=4              ; 0..100, red/green/blue stripes
Vignette=15         ; 0..100, darker corners
ScanlineSize=auto   ; height of one scanline in pixels

[Panorama]
Enabled=1           ; 0 = turn the mod off without uninstalling
Log=0               ; 1 = write sc4panorama.log (for bug reports)
```

- **Borderless (default):** like most modern games, it uses your desktop's resolution and refresh rate. To get 144/165/240 Hz, set it in Windows *Settings → Display → Advanced display*. `Width`, `Height` and `RefreshRate` are ignored.
- **Fullscreen:** `auto` uses your desktop resolution, and `RefreshRate=auto` picks the highest rate your monitor supports. If the rate you pick isn't supported, the closest lower one is used. If the resolution isn't supported, your desktop resolution is used.
- Any `-r1920x1080x32`-style options in your shortcut are replaced by the ini values.
- If the game is installed under `Program Files`, run Notepad as administrator, or Windows won't let you save the file.

## 📺 CRT filter

An optional tube monitor look. It is **off by default** and works in borderless mode only.

Press <kbd>Ctrl</kbd>+<kbd>F11</kbd> in game to open its menu:

| Key | Action |
|---|---|
| <kbd>Ctrl</kbd>+<kbd>F11</kbd> | Open or close the menu |
| <kbd>↑</kbd> <kbd>↓</kbd> | Choose a line |
| <kbd>←</kbd> <kbd>→</kbd> | Change the value |
| <kbd>Enter</kbd> | Switch the filter on or off, or reset to the defaults |
| <kbd>Esc</kbd> | Close and save |

Changes show at once and are saved to `sc4panorama.ini`.

**Recommended settings**

| Look | Scanlines | Mask | Vignette | Scanline size at 1080p / 1440p / 4K |
|---|---|---|---|---|
| Soft PC monitor (default) | 15 | 4 | 15 | Auto (2 / 3 / 4 px) |
| Retro, stronger lines | 35 | 6 | 35 | 3 / 4 / 6 px |

Tested at 1920×1080; the values for higher resolutions are suggestions.

The filter is a see-through, click-through window laid over the game, so the game's own drawing isn't touched. That also means no screen curvature, blur or glow. It shows up in Windows screenshots (<kbd>Win</kbd>+<kbd>PrtScn</kbd>).

## 🪟 Why borderless?

SimCity 4 is from 2003. Its fullscreen mode is DirectX 7 "exclusive fullscreen", which doesn't hold up on Windows 10/11. At 1920×1080 and 165 Hz, every alt-tab caused:

- **White textures.** Leaving fullscreen wipes the textures held on the graphics card. The game doesn't upload them again, so terrain and lots come back as white squares.
- **Smeared, doubled images.** The game keeps a cached copy of the screen, and alt-tab wipes that too. Scrolling then stamps old pieces of the picture on top of each other, especially around the UI panels.
- **Slow switching.** The monitor goes black and switches modes every time you leave or come back.
- **16-bit color.** In fullscreen the game insists on 16-bit color, which modern Windows only emulates. You get visible banding.

Repairing this inside fullscreen was tried several ways: managed textures, moving the cached screen copy to system memory, re-hooking DirectDraw. Each attempt either did nothing or caused black screens, because the game draws directly into some of those textures itself.

A borderless window avoids all of it, because the display mode never changes. Alt-tab is instant, nothing gets wiped, and the game runs at your desktop's refresh rate in 32-bit color. If you still want the old behaviour, set `Mode=fullscreen`.

## 🔍 How it works

SC4 Panorama is a single `dsound.dll` placed next to `SimCity 4.exe`. The game loads DirectSound at startup, and Windows picks the `dsound.dll` in the game's folder first. That lets the mod run before the game's own code does:

1. **Sound is passed through.** Every DirectSound call goes on, untouched, to the real `dsound.dll` in the Windows system folder.
2. **Display options are added to the command line.** The mod gives the game the same options you could type into a shortcut yourself: `-w` (or `-f`) and `-CustomResolution:enabled -r1920x1080x32`. Your other options, such as GOG's `-CPUCount:1`, are kept.
3. **Borderless:** when the game creates its window, the mod removes the title bar and frame and sizes the window to the screen. If the game tries to put them back, the mod undoes it.<br/>
   **Fullscreen:** when the game switches the display mode, the mod adds the refresh rate the game leaves out.

It does this by intercepting a few Windows functions the game calls: `GetCommandLineA`, `CreateWindowExA`, `SetWindowPos` and `MoveWindow`, plus DirectDraw's `SetDisplayMode` in fullscreen. For the <kbd>Ctrl</kbd>+<kbd>F11</kbd> menu it watches the keys typed into the game's own window, not other programs. The changes happen only in the game's memory, while it runs.

What it **doesn't** do:
- change `SimCity 4.exe`, the `.dat` files, your saves or any Windows setting
- connect to the internet
- write anything except `sc4panorama.log` (only when `Log=1`) and the `[CRT]` lines of `sc4panorama.ini` (only when you change them in the menu)

The code in [`src/`](src) is commented for anyone who wants to check it. Start with [`src/panorama.h`](src/panorama.h).

## 🔧 Troubleshooting

| Problem | What to do |
|---|---|
| Wrong refresh rate | In borderless mode the game follows your desktop: check Windows *Settings → Display → Advanced display*. In fullscreen mode, set `Log=1`, start and quit the game, then attach `Apps\sc4panorama.log` to an issue. |
| Window has a title bar / doesn't cover the screen | Set `Log=1`, start and quit the game, then attach `Apps\sc4panorama.log` to an issue. |
| Crashes right at startup now and then | This happens without the mod too (see [Known issues](#%EF%B8%8F-known-issues)). Start the game again. |
| Black screen / won't start every time | Set `Enabled=0` to check whether the mod is the cause. Another `dsound.dll` (e.g. DSOAL) can't run at the same time; keep a copy of it before overwriting. |
| Antivirus warning | The mod is a `dsound.dll` that sits between the game and Windows, and some scanners flag that pattern. The full source is here, and you can build the DLL yourself. |

> [!TIP]
> The log file may contain your Windows user name inside folder paths. Check it before posting it publicly.

## ⚠️ Known issues

- **Occasional crash at startup.** On modern systems SimCity 4 sometimes crashes while its graphics start up. This happens with or without the mod. Starting the game again usually works.
- **The UI doesn't scale up.** SimCity 4's UI already anchors itself to the screen edges, so it fits 16:9 without changes (checked at 1920×1080: region view, city view, panels, tutorials). It's drawn at a fixed pixel size though, so on 1440p and 4K screens it looks small.
- **Fullscreen mode still breaks on alt-tab.** That's why borderless is the default. See [Why borderless?](#-why-borderless)
- **Not tested together with other graphics wrappers** (dgVoodoo, DXVK, etc.).

## 🛠️ Building

You need Visual Studio 2022 or newer (the free Build Tools are enough) with the *Desktop development with C++* workload.

```bat
build.bat
```

The output goes to `build\`: `dsound.dll` and the release zip.

## 📄 License

[MIT](LICENSE).

---

<div align="center">
<sub>
SimCity is a trademark of Electronic Arts Inc. This is an unofficial fan project, not affiliated with or endorsed by EA or Maxis.
</sub>
</div>
