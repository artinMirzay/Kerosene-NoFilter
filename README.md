# No Filter for Kerosene
<img width="2172" height="724" alt="image" src="https://github.com/user-attachments/assets/2d83f14c-2bc7-4e86-84af-d7f9792fd370" />

Want to lose the warm tint in GTA VI but keep the heat shimmer over the roads? No Filter lets you adjust five effects independently from the Kerosene menu. No VISE installation required.

## Features

- Adjust vignette, colour tint, film grain, lens effects and heat haze.
- Set a slider to **0%** to remove an effect, **50%** to keep half or **100%** for the original look.
- Close the menu and press **U** to compare. Press it again to return to your settings. You can change the key in the menu.
- Keep your settings between sessions with Kerosene’s **Save Addon Values**.

## Requirements

- GTA VI 1.0.2.1 on Windows x64, single-player. Tested on **Kevroq**.
- [Kerosene](https://github.com/ACDevkit/Kerosene) 0.10.0 or newer with ViceHook.

## Install

1. Close the game. If you downloaded the source, [run `build.bat`](GUIDE.md#build-and-tests) first.
2. Copy `NoFilter.asi` and `NoFilterTimecycle.dll` into `mods` beside `Kerosene.asi`.
3. Open **Kerosene → Addons → No Filter** and turn on **Enable No Filter**.

By default, the vignette and warm tint disappear. The other three effects stay at full strength.

## Credits

[keiranross](https://github.com/keiranross/nofilter) created No Filter and the original [VISE](https://github.com/letilav0/VISE) timecycle overrides. [artinMirzay](https://github.com/artinMirzay) ported it to Kerosene and ViceHook.

[Settings and troubleshooting](GUIDE.md) · [Full credits](GUIDE.md#credits) · [GPL-3.0](LICENSE)
