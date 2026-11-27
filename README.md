Screen region filter
========================

A small portable utility for applying colour filters to a specific region of your screen, based on the [Windows Magnification Sample program](github.com/microsoft/Windows-classic-samples/tree/main/Samples/Magnification).

Define a rectangle with two mouse clicks, then toggle inversion, grayscale, and brightness using keyboard controls. 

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
| `W` | Cycle brightness level: 100% → 80% → 60% → 40% → 100% |

These can be combined - for example, inversion + 60% brightness, or grayscale + inversion.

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

Presets store the region position, size, and all filter settings (inversion, grayscale, brightness level).

| Key | Action |
|-----|--------|
| `Ctrl+1` – `Ctrl+9` | Save current region and settings to slot 1–9 |
| `1` – `9` | Load preset from slot 1–9 (after launching the EXE) |
| `0` | Cycle through all saved presets in order |

Any preset rectangle settings persist between settings in `saved_rects.txt` which is written to the **working directory** at the time the app is launched - this may differ from the directory the executable lives in, depending how you invoke it (shortcut, AHK macro, etc). Multiple running instances share the same preset file.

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
