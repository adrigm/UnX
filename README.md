# ***"Untitled" Project X***
Technical Fixes and Enhancements for ***Final Fantasy X | X-2 HD Remaster***

### FFX field panels in UnX 0.11.0 and Manager 1.1.0

[Download UnX 0.11.0 for Windows, Linux and Steam Deck](https://github.com/adrigm/UnX/releases/tag/v0.11.0) · [Release notes](docs/RELEASE-0.11.0.md)

Open **Gameplay** in [UnX Manager](launcher/README.md) to enable either
panel independently. Both are on by default and use the game's text language.

- **L3** cycles the Thunder Plains counter through compact, full and off.
  Compact shows consecutive dodges. Full adds your best streak, bolts,
  dodges and hits. UnX remembers the last mode, including off.
- **R3** opens the bestiary on the right. It follows the current Monster Arena
  region and shows portraits, names and progress out of ten for each fiend.
  Press **R3**, **Circle** or **B** to close it. Movement stays available.

The [field panel guide](docs/FFX-PANELS.md) covers controls, language selection,
positioning and troubleshooting. This source version has 128 manager settings.

### Previous release for Windows and Linux

The [0.10.0 release](https://github.com/adrigm/UnX/releases/tag/v0.10.0)
contains Manager 1.0.1 and predates the field panels.
UnX 0.10.0 disables the legacy texture cache under Wine/Proton to avoid the
SteamOS startup crash; texture injection stays available and native Windows
cache behavior is preserved. The obsolete Special K updater is disabled.
See [release notes and validation limits](docs/RELEASE-0.10.0.md).

The self-contained [SteamOS handoff](docs/STEAMOS-HANDOFF.md) and
[user-local setup script](scripts/steamos-test-setup.sh) describe the historical
Manager 1.0.0 baseline used to investigate the issue. Their pinned binaries and
checksums intentionally remain unchanged; use the new release for the fix.

### Steam 2026 compatibility fork

This fork fixes the FFX x2/x4/x8 speed-boost crash with Steam build `25501027`.
The updated executable moved the game-tick and audio functions. UnX now finds
their entry points with unique instruction signatures and checks hook and
memory operations before applying a patch. The affected quick-load, time-stop,
and cheat targets have also been updated.

The legacy Special K warning about an infinite XInput haptic-feedback loop is
filtered when connecting a controller. Its recursion protection remains active;
other warnings and the controller/rumble settings are preserved.

For an existing UnX installation, close the game, back up `unx.dll`, and replace
it with the Win32 DLL from this fork's release. Keep the legacy Special K
`dxgi.dll` supplied with UnX. Cycle FFX speed with **Ctrl+Shift+H** or your
configured controller shortcut.

See [build and test instructions](BUILD.md) and the
[compatibility and validation notes](COMPATIBILITY.md).

---

Originally envisioned as a quick-fix solution for a few technical problems in the otherwise excellent PC port of ***Final Fantasy X | X-2 HD Remaster***, this mod aims to customize some of the game's internal working systems such as cutscene skipping, UI and language selection. The "fix" part of the mod should still be very minimal, but there is still room to polish off many aspects of gameplay.

This mod is derived partially from work done on language selection by the Steam community; refer to `AUTHORS`. _If you find your name in there (Steam username) and would like to be credited differently, please let me know on Steam._

&nbsp;&nbsp;&nbsp;If you would like to donate for my work, I have a Pledgie campaign setup for this project.<br><br>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<a href='https://pledgie.com/campaigns/31692'><img alt='Click here to lend your support to: &quot;Untitled&quot; Project X and make a donation at pledgie.com !' src='https://pledgie.com/campaigns/31692.png?skin_name=chrome' border='0' ></a>

<hr>

**NOTE:** _The code in this repository pertains only to ***unx.dll***._
>The source code for the ***dxgi.dll*** is in my [Special K repository](https://github.com/Kaldaien/SpecialK/). Compiling and distributing that project is complicated and I have not had time to simplify the process. If you wish to contribute to this project, you will have to contact me on Steam and I can walk you through getting that all done. It seems unlikely that anyone would need to work on that part of the project to contribute, it only handles non-game specific render stuff.
