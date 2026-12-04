Screen region filter
========================

A small portable utility for applying colour filters to a specific region of your screen, based on the [Windows Magnification Sample program](github.com/microsoft/Windows-classic-samples/tree/main/Samples/Magnification).

Define a rectangle with two mouse clicks, then toggle inversion, grayscale, brightness and colour tint using keyboard controls. 

Save up to 10 regions with their settings and recall them instantly with a numbered shortcut. Useful if you work in dark mode but regularly encounter bright content you can't control: shared screens in video calls, legacy apps, PDFs, e-learning platforms. This is a portable app - just run the executable. Shortcuts are configurable via a plain text file.

## Usage

### Defining a region

When the app launches it goes full-screen in selection mode (crosshair cursor). Click two points — top-left then bottom-right — to define the filter region. No click-and-drag required.

### Filter controls

These keys are active once a region has been selected. The window must have focus (i.e. not be pinned — see below).

| Key | Action |
|-----|--------|
| `I` | Toggle inversion on/off |
| `C` | Toggle colour/grayscale |
| `W` | Cycle brightness: 100% → 90% → 80% → 70% → 60% → 50% → 40% → 100% |
| `T` | Cycle colour tint: off → warm 1 → warm 2 → warm 3 → sepia → off |

These can be combined - for example, inversion + 60% brightness, grayscale + inversion, or 80% brightness + warm 2.

**Colour tint (v1.0.6a):** the warm levels shift the white point towards a paper-like, less blue white (similar to Windows Night light, but only inside the filter region) while colours stay recognisable. Sepia gives a brown/beige look; note that it makes red, green and orange status colours harder to tell apart. Brightness step, minimum brightness, tint key and the warm levels (`WarmTint1`-`WarmTint3` as R,G,B multipliers) are configurable in `shortcuts.txt`.

### Pinning (click-through mode)

| Key | Action |
|-----|--------|
| `Ctrl+Shift+P` | Toggle pin/unpin (global hotkey, works even when the window doesn't have focus) |

When **pinned**, the filter overlay becomes transparent to mouse and keyboard input — you can interact normally with whatever is underneath.

**Borderless pinned mode (v1.1):** while pinned, the title bar and system frame are removed. Only a thin frame remains around the filtered area (the filtered area itself does not move):

| Frame action | Result |
|---|---|
| Drag the top edge (middle part, with grip) | Move the filter |
| Alt + drag any edge | Move the filter |
| Drag the left / right / bottom edge | Resize |
| Drag a corner (also the top corners) | Resize diagonally |

When unpinned, the normal title bar returns at the new position/size. Frame thickness and colour are configurable in `shortcuts.txt` (`PinnedBorderSize`, `PinnedBorderColor`). Borderless mode is not used when the window is in full-screen mode. When **unpinned**, focus returns to the filter window so you can adjust settings.

### Saving and loading presets

Presets store the region position, size, and all filter settings (inversion, grayscale, brightness, tint).

| Key | Action |
|-----|--------|
| `Ctrl+1` – `Ctrl+9` | Save current region and settings to slot 1–9 |
| `1` – `9` | Load preset from slot 1–9 (after launching the EXE) |
| `0` | Cycle through all saved presets in order |

Presets are stored in `saved_rects.txt` and shortcuts in `shortcuts.txt`. Multiple running instances share the same preset file.

**Settings location (v1.0.6a, portable):** both files are stored **next to the executable**, regardless of how the app is launched (shortcut, AHK macro, autostart, etc.). If that folder is not writable (for example under Program Files), `%LOCALAPPDATA%\ScreenRegionFilter` is used instead. Settings files found in the working directory (the behaviour of earlier versions) are copied over automatically on first start. Presets saved by earlier versions keep working, and presets saved by v1.0.6a remain readable by earlier versions.

### Multiple instances

| Key | Action |
|-----|--------|
| `Ctrl+N` | Launch a new instance to define an additional filter region |

Each instance operates independently with its own filter settings. Run as many as you need for different regions simultaneously.

### Customising shortcuts

All shortcuts except the number keys and `Ctrl+N` are configurable via `shortcuts.txt` in the same directory as the executable. The file is created with defaults on first run. Changes take effect after restarting the app.

```
ToggleInvertKey=I
ToggleGrayscaleKey=C
CycleWhiteLevelKey=W
GlobalHotkeyKey=P
GlobalHotkeyModifiers=CTRL+SHIFT   # combine with +, e.g. CTRL+ALT
```

## Development

Open `cpp/MagnifierSample.sln` in Visual Studio 2022. Build and run from there — the debugger works normally. The executable lands in `cpp/x64/Debug/ScreenFilterWindow.exe`.

Requirements:
- Visual Studio 2022 with the C++ desktop workload
- Windows 10 SDK (build 17763 or later)


## Releasing

Releases are built and published automatically by GitHub Actions when a semver tag is pushed. Use the included script to tag and push:

```bash
./release.sh          # bump patch version (e.g. v1.0.4 → v1.0.5)
./release.sh minor    # bump minor version
./release.sh major    # bump major version
```

The script checks that the working copy is clean, shows you the new version, asks for confirmation, then creates an annotated tag and pushes it. The Actions workflow builds the Release binary and publishes a GitHub Release with the executable attached.
