SC4 Panorama 1.1.0
==================

Runs SimCity 4 Deluxe (1.1.641) at your desktop resolution and refresh
rate (e.g. 1920x1080, 165 Hz) in a borderless window. Alt-tab just works.


WHAT'S IN THIS ZIP
------------------
    Apps\dsound.dll        the mod
    Apps\sc4panorama.ini   its settings
    README.txt             this file
    LICENSE.txt            MIT license (no need to copy it anywhere)


INSTALL (drag and drop)
-----------------------
1. Open your game folder, the one that contains the "Apps" folder:
       GOG:   <GOG games folder>\SimCity 4 Deluxe Edition
       Steam: <Steam folder>\steamapps\common\SimCity 4 Deluxe
   Not sure where it is? In Steam: right-click the game > Manage >
   Browse local files. In GOG Galaxy: the game's settings button >
   Manage installation > Show folder.

2. Drag the "Apps" folder from this zip onto that game folder.
   When Windows says the folder already exists, choose to merge it
   (or "Replace the files in the destination").

3. Start the game as usual. That's it.

Afterwards the game's Apps folder holds two new files, right next to
"SimCity 4.exe":
    dsound.dll
    sc4panorama.ini

Nothing goes anywhere else. If you prefer, copy those two files into
the Apps folder by hand instead of dragging the folder.

If the game is under "Program Files", Windows may ask for administrator
permission while copying. Click Continue.


UNINSTALL
---------
Delete these from the game's Apps folder:
    dsound.dll
    sc4panorama.ini
    sc4panorama.log   (if present)

Left over from older versions (delete them too if present):
    sc4panorama-README.txt, sc4panorama-LICENSE.txt


SETTINGS (Apps\sc4panorama.ini, open with Notepad)
--------------------------------------------------
    Mode=borderless   Default. Uses your desktop's resolution and refresh
                      rate. Set the refresh rate in Windows:
                      Settings > Display > Advanced display.
    Mode=fullscreen   The game's own fullscreen. Width, Height and
                      RefreshRate only apply in this mode. Alt-tab breaks
                      textures.
    Filter=1          [CRT] section: old tube monitor look (scanlines,
                      color mask, darker corners). Borderless only.
                      Off by default. In the game, Ctrl+F11 opens a
                      menu to switch and adjust it (arrows, Enter, Esc).
    Enabled=0         Turns the mod off without removing it.
    Log=1             Writes Apps\sc4panorama.log (for troubleshooting).

Save, then restart the game.


TROUBLESHOOTING
---------------
    - The game crashes at startup now and then: this happens without the
      mod too. Start it again.
    - Black screen / won't start every time: try Enabled=0. If that fixes
      it, the mod is the cause; set Log=1, start and quit the game, and
      check sc4panorama.log.
      The log may contain your Windows user name in folder paths. Check
      it before posting it publicly.
    - If the game version isn't 1.1.641 the mod switches itself off
      (sound still works).

The mod doesn't change game files, saves or Windows settings, and doesn't
connect to the internet. SimCity is a trademark of Electronic Arts Inc.;
this is an unofficial fan project.
