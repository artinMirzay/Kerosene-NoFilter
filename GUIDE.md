# No Filter for Kerosene — Full guide

Adjust GTA VI's vignette, colour tint, film grain, lens distortion and heat haze from **Addons > No Filter**. Press **U** with the menu closed to compare your settings with the original picture.

This is [artinMirzay](https://github.com/artinMirzay)'s independent C++ port of [No Filter by keiranross](https://github.com/keiranross/nofilter). It runs through Kerosene and ViceHook without a separate VISE installation.

**Version 0.1.0** targets GTA VI 1.0.2.1 on Windows x64 in single-player. The maintainer tested it in-game on Kevroq. Automated tests also passed under Wine. Other compatibility layers remain unverified.

## Install

If you downloaded **Code > Download ZIP**, [build the two files](#build-and-tests) first. If you already have both files, follow the steps below.

1. Close the game. Use a working Kerosene installation with addon API 1.1 or later (Kerosene 0.10.0+) and its compatible ViceHook.
2. Copy **NoFilter.asi** and **NoFilterTimecycle.dll** from the package together into the same mods folder as **Kerosene.asi** and **ViceHook.dll**. Leave your existing files in place. The source folder and sample settings can stay outside the game.
3. Start the game, load a save and open **Addons > No Filter**. Turn on **Enable No Filter**. It starts off on first use. Check that **Status** reaches **Active**.
4. Close the menu and press **U** once to see the game's filters. Press it again to return to your settings. You can also use **Compare with Game** in the menu.

Avoid running another timecycle hook, including VISE's timecycle feature, alongside this build. Two mods trying to change the same function can conflict.

## What the sliders mean

Each number is the percentage of the original effect you keep. At 0% the effect is removed, 50% keeps half, and 100% leaves it entirely to the game.

| Control | Initial value | What it adjusts |
| --- | ---: | --- |
| Vignette | 0% | Edge shading, the dark upper gradient and dynamic screen shading |
| Colour Filter | 0% | Colour temperature and tint |
| Film Grain | 100% | Noise added by certain effects |
| Lens Effects | 100% | Chromatic aberration and lens distortion |
| Heat Haze | 100% | Minimum and maximum shimmer on four layers |

**Compare Key** accepts a letter, digit, F1 through F24, a named key such as NUMPAD1, or NONE to disable the shortcut. Choose a free key. ViceHook reserves its reload and console shortcuts. The addon ignores compare presses while the Kerosene menu is open. Other overlays may still use the same key.

**Reset No Filter** restores the table above and U. Kerosene's **Save Addon Values** setting controls whether the master switch, sliders and key are remembered. Comparison is temporary. **Turn Everything Off** also disables No Filter.

### Optional live settings file

The menu works by itself. To edit a preset in a text editor, copy `nofilter.example.ini` as `nofilter.ini` into the following folder after Kerosene has loaded the addon once.

```text
mods\Kerosene\addons\io.github.artinmirzay.nofilter\
```

As in the original script, `true` removes the effect, `false` keeps it and a number between 0 and 1 keeps that fraction. For example, `vignette = 0.5` keeps half. Set `compare_key = ""` to disable the shortcut. Use one setting per line in UTF-8. Lines starting with # or a semicolon are comments.

The addon reads the file on first use and checks its timestamp about once a second while enabled or while the menu is open. At startup and after an edit, file entries override the corresponding menu values. Later menu changes work until the next edit or restart. The file never turns the addon on. A malformed file or one larger than 4 KiB is ignored. Removing it stops future imports and keeps the current settings. Use Reset to restore defaults.

## How it works

The game calculates screen effects from weather and other visual modifiers. ViceHook supplies the game's module address and keyboard events. Kerosene supplies the controls, settings, log and lifecycle. Neither API provides No Filter's individual post-weather overrides.

The helper checks the mapped game's build stamp, image size and three code patterns from the published VISE 1.0.2.1 profile. It looks up all 26 names in the game's own table and checks the frame range before installing a single MinHook hook. The game finishes its normal update first. For each affected value the helper then computes

```text
result = neutral + fraction_kept * (fresh_game_value - neutral)
```

Three gradient multipliers use 1 as neutral. The other 23 values use 0. Partial strengths follow each fresh update instead of the original script's ten samples per second. The helper skips unmodified groups. It never writes a saved weather snapshot back to the game. Changes are in memory. There are no game-save or game-file edits.

When off, comparing, or at 100% on every slider, the helper stops overriding values. The next normal game update supplies the originals. The helper remains loaded after first activation and an installed hook continues forwarding calls until game exit. This keeps ViceHook's Insert reload from unloading code while it is running. A three-second timeout also stops overrides if addon ticks stop. A blocked or paused game can briefly show the game's defaults on resuming.

**To update or remove**, fully exit the game first. Replace both files together or remove those two files. The settings directory is separate. Insert reloads the addon interface but cannot replace a resident helper.

## In-game checklist

- Check an outdoor view with a bright sky or wall. With default settings and the menu closed, compare twice with U. Look at the top and corners, then the colour tint. Check that each press produces just one change.
- Move one slider at a time through 0%, 50% and 100%. Change weather or time of day. The partial effect should track the changing scene. Check heat haze on a sunny road and grain or distortion in scenes where the game actually uses them.
- Try Compare with Game, a remapped key and NONE. Check that the hotkey does nothing with the Kerosene menu open. Try editing the optional file and confirm the menu values change too.
- Turn every slider to 100%, then test the master switch, Turn Everything Off and disabling the addon in Kerosene. Check that each returns control to the game. Test Insert, a save load, character changes and a full restart with addon saving on and off.
- Check **ViceHook.log** for `nofilter:`. When active it logs strengths, then original values that differ from fully removed effects after about two seconds and every five minutes. It skips unchanged values. There is no separate VISE log.

If **Status** stays at **Waiting for update**, the hook has yet to see a fresh game update. **Needs 1.0.2.1**, **Profile mismatch**, **Invalid timecycle data** or **Hook unavailable** mean the addon could not verify the build, locate the expected code, verify all values or install the hook. **Game data changed** stops overrides if the table changes. Turn it off, close the game and check for conflicting graphics mods. Record your game build, layer, Kerosene and ViceHook versions, status and relevant log lines. Do not bypass these checks.

## Build and tests

The source directory is self-contained. Run the commands from the directory containing `build.bat`. The two output files are in `build`. Nothing is automatically installed.

- Windows with Visual Studio 2022 and Desktop development with C++ installed, run `build.bat` from an x64 Native Tools prompt.
- Linux with MinGW-w64 and binutils, run `./build.sh`. For Debian's POSIX variants you can use `CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix ./build.sh`.
- Run `tests/test-logic.sh` with Linux g++ and sanitizers. After the cross-build run `tests/test-windows.sh` with the same compiler environment and Wine. Set WINE to the path to your Wine executable if needed.

The Windows tests load the built files with a mock ViceHook and Kerosene host. Inert test images exercise scanning, rejection and hook installation. A separate test calls the post-update code with a simulated weather function. The tests never run code from GTA VI. They cannot establish game compatibility, visual quality, real reload timing or frame rate.

## Credits

- **[keiranross](https://github.com/keiranross)** wrote the [original No Filter Luau script](https://github.com/keiranross/nofilter/blob/a7ced023550c1c0243bbf6e0ba3f56bf88daf377/nofilter.luau) and [introduced timecycle overrides in VISE](https://github.com/letilav0/VISE/commit/15cb6683eb1de6b294dd4e2129bee4569c07fbcc). This port keeps the original five groups, all 26 variables, default strengths, blending formula and comparison shortcut.
- **[letilav0 and the VISE contributors](https://github.com/letilav0/VISE/tree/2c59ea61203d2c281c9e4312345ff906664d7f7c)** provided the [game profile](https://github.com/letilav0/VISE/blob/2c59ea61203d2c281c9e4312345ff906664d7f7c/profiles/1.0.2.1.json), timecycle data layout, update order, hashing and [key-name mapping](https://github.com/letilav0/VISE/blob/2c59ea61203d2c281c9e4312345ff906664d7f7c/plugins/luau/src/input_keys.cpp). [iWebbIO](https://github.com/letilav0/VISE/commit/705e75c017eeb73bd9a77bfa85a39484521292ae) improved bounds checks and fault handling in VISE's implementation.
- **[ACDevkit and the Kerosene contributors](https://github.com/ACDevkit/Kerosene/tree/ba9169ab45012678344d6495597385c6962bf197)** provided the menu, settings system, addon header and example build script. [NaVAWU](https://github.com/ACDevkit/Kerosene/pull/30) created the addon API and example. [Kyuhl](https://github.com/ACDevkit/Kerosene/pull/102) added the spawning functions in the bundled 1.2 header. No Filter itself uses API 1.1.
- **[Ethan Aldrich (0x000NULL)](https://github.com/0x000NULL/vicehook)** created ViceHook. The game address and keyboard declarations used here come from [ACDevkit's ViceHook fork](https://github.com/ACDevkit/vicehook/tree/7490df3785124d520f6271d6fed5b6a3189045e5).
- **Tsuda Kageyu and the [MinHook contributors](https://github.com/TsudaKageyu/minhook/tree/c3fcafdc10146beb5919319d0683e44e3c30d537)** provided MinHook 1.3.4, compiled into the timecycle helper. **Vyacheslav Patkov** wrote the Hacker Disassembler Engine used by MinHook.

## License

This C++ adaptation of No Filter, dated 2026-12-17, is distributed under the [GNU General Public License version 3](LICENSE), without warranty. The port adds the Kerosene menu, saved settings, a native timecycle helper and an optional live settings file.

The [VISE](third_party/vise/LICENSE), [Kerosene](third_party/kerosene/LICENSE) and [ViceHook](third_party/vicehook/LICENSE) components retain their MIT notices. [MinHook and HDE](third_party/minhook/LICENSE.txt) retain their BSD notices.
