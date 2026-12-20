# UnX 0.11.0 and UnX Manager 1.1.0

Track consecutive lightning dodges and Monster Arena captures while exploring
Spira in **Final Fantasy X HD Remaster**. You can turn each panel on or off
under **Gameplay** in UnX Manager. Both start enabled.

## Controls

- **L3** cycles through compact, full and off in the Thunder Plains. Compact
  shows the current streak. Full adds your best streak, lightning bolts,
  dodges and hits. UnX remembers the last mode, including off.
- **R3** opens the bestiary on the right. It follows your current region,
  shows a portrait and a count out of ten for each fiend, and highlights
  completed entries in gold. Press **R3**, **Circle** or **B** to close it.
  You can keep moving with the panel open.

The bestiary covers 102 fiends across all 13 Monster Arena regions. Both
panels follow the game's text language independently of voice settings.
The counter defaults to the top left beside the minimap. You can choose the
top right in the manager.

## Downloads

| Platform | File |
| --- | --- |
| Windows x64 | `UnX-Manager-1.1.0-windows-x64.exe` |
| Linux x86-64 and Steam Deck | `UnX-Manager-1.1.0-linux-x86_64.AppImage` |
| Manual installation | `UnX-0.11.0.zip` |

Choose one manager for your system. Each includes the full mod. Close the
game, open the manager, select your Steam installation and apply the update.
On Linux, mark the AppImage as executable first. Start the game once through
Steam if the Proton prefix has yet to be created.

The mod reads names, menu graphics and monster models from the installed game.
It stores the last display mode in `UnX_Booster.ini` and leaves saves alone.

## Compatibility

This release retains the Wine and Proton texture cache workaround from
0.10.0. On Steam Deck, the panels use the controller assigned through Steam
Input. On native Windows, automatic selection also detects additional XInput
pads and supported DualSense and DualShock 4 controllers.

Windows gameplay testing covered both panels. Automated checks covered all
eight text languages, the 102 portraits and the 1280 × 800 layout. A live
Steam Deck test of this release is still pending.

[Field panel guide](https://github.com/adrigm/UnX/blob/v0.11.0/docs/FFX-PANELS.md) · [Installation and backups](https://github.com/adrigm/UnX/blob/v0.11.0/launcher/README.md)
