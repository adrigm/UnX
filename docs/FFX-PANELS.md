# FFX field panels

Close FFX, choose **Gameplay** in UnX Manager and apply the settings. The
first three controls switch each panel on or off and position the lightning
counter. They only affect Final Fantasy X. Neither panel pauses the game,
moves the player, changes capture counts or writes to saves.

## Lightning dodging

Enter the Thunder Plains to see the counter. Press **L3** (click the left
stick) to cycle through these modes.

| Mode | Display |
| --- | --- |
| Compact | Lightning symbol and consecutive dodges. The number turns gold at 200. |
| Full | Current streak, best streak, bolts, dodges and hits. |
| Off | Hidden until the next L3 press in the Thunder Plains. |

The counter starts in compact mode and remembers the last selection even
after a restart. Disabling it in the manager also disables L3. Re-enabling
it restores your last selection. If you left it off, press L3 once.

The default position is at the top left beside the minimap. You can choose
the top right. While the bestiary occupies the right side, the counter uses
the left side to keep both panels visible.

The active streak comes from the current field script in the north and
south. It resets with the minigame. The best streak and totals come from
the travel agency book statistics. Hits are bolts minus dodges. UnX waits
for the dodge window to close before reporting the outcome.

## Monster Arena captures

**R3** (click the right stick) opens the bestiary on the right. **R3**,
**Circle** or **B** closes it. You can walk with the panel open. It updates
as you change regions. Each row has a portrait, a name and a count out of
10. Gold marks completed entries. The header totals the current region.

The list follows the 13 Monster Arena rosters and their 102 counters.
For example, the Moonflow belongs to Djose and the capturable fiends in
Zanarkand count toward Mt. Gagazet. The two Gemini have separate counts.
Locations outside the rosters display a message in the current language.

## Language and controls

The panels read the active text language separately from the voice, sound
effect and video settings. Japanese, English, French, Spanish, German,
Italian, Korean and Traditional Chinese are supported. The manager reads
the launcher's `GameSetting.ini` in the user's Documents folder or Proton
prefix for the three new controls. It falls back to English if unavailable.

If a stick click triggers another action, check its binding in Steam Input.
Use a normal left or right stick click. UnX keeps existing button combinations
such as Back + R3 for screenshots. On Windows, automatic controller selection
also checks the other XInput slots and supported Sony pads. On Steam Deck
the panels follow UnX's existing controller slot through Steam Input.

## Settings and game resources

The settings live in `UnX_Booster.ini`. The manager preserves the in-game
`LightningMode` number (0 off, 1 compact, 2 full).

```ini
[Panels.FFX]
Lightning=true
Bestiary=true
LightningCorner=left
LightningMode=1
```

UnX reads names, fonts, menu artwork and monster models from the installed
`data/FFX_Data.vbf`. It renders portraits in memory. The package contains
no extracted FFX assets. If an unknown game layout or missing archive
prevents the panels from loading, check the `[Panels]` entries in
`logs/UnX.log`. See [the build guide](../BUILD.md) for offline checks.

The save layout and field scripts were cross-checked against
[Fahrenheit](https://github.com/fahrenheit-crew/fahrenheit) and
[FFXDataParser](https://github.com/Karifean/FFXDataParser).
[Monster Arena rosters](https://strategywiki.org/wiki/Final_Fantasy_X/Monster_Arena)
provide a reference for the regional groupings.
