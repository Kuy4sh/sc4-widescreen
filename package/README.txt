SC4 Panorama 1.0.0
==================

Runs SimCity 4 Deluxe (1.1.641) at your desktop resolution and refresh
rate (e.g. 1920x1080, 165 Hz) in a borderless window. Alt-tab just works.


INSTALL
-------
Copy the two files INSIDE this zip's "Apps" folder into the game's Apps
folder, next to "SimCity 4.exe":

    dsound.dll
    sc4panorama.ini

The game's Apps folder:
    GOG:   <GOG games folder>\SimCity 4 Deluxe Edition\Apps
    Steam: <Steam folder>\steamapps\common\SimCity 4 Deluxe\Apps

Shortcut: drag the zip's "Apps" folder as it is onto the game folder
("SimCity 4 Deluxe Edition" or "SimCity 4 Deluxe"). If Windows asks
whether to merge the folders, say yes.

Nothing needs to go anywhere else. Then start the game as usual.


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
