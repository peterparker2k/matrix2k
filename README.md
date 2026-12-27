# matrix2k

[![Build](https://github.com/peterparker2k/matrix2k/actions/workflows/build.yml/badge.svg)](https://github.com/peterparker2k/matrix2k/actions/workflows/build.yml)

A Matrix screensaver for Windows: the code rain as in the first film, the phone
trace, *Hello Neo*, and faces that appear out of the rain.

First released in summer 1999, shortly after the first movie. Still raining.

*When you look into the matrix, the matrix looks at you!*

<p>
  <img src="docs/rain.png" height="400" alt="Code rain">
  <img src="docs/faces.png" height="400" alt="Faces">
</p>

## Five parts

- **Title & Credits**
- **Telephone Sequence**
- **Hello Neo**
- **Matrix Code**
- **Faces**

## Install

1. Download the zip from the
   [latest release](https://github.com/peterparker2k/matrix2k/releases/latest)
   and unzip it.
2. Right-click `matrix_reloaded.scr` and choose **Install**, or **Test** to
   just watch it.

It is a single file for 64-bit Windows and needs nothing else. The file is not
signed, so Windows may warn you about it.

## Settings

<img src="docs/settings.png" alt="Settings dialog, General tab">

The rain comes in green, blue, red, amber, purple, white or any **color** you
pick yourself.

The **Rain** tab sets how the code rain behaves, with a small live preview. The
rain works as in the first film: My version of the rain of the 1999 version, written
from memory after one viewing, is one checkbox away.

The **Faces** tab has an editor for the camera's route: click to add a point,
drag to move it, use the mouse wheel to change its size, right-click to delete
it. 

## History

| Year | |
|---|---|
| 1999 | First release |
| 2000 | V1.1 with working password protection, then Matrix2k (V2.0 and V2.1): sound, settings dialog, Windows 2000 |
| 2003 | Multi-monitor version |
| 2015 | Source code moves to GitHub |
| 2020 | V2.23: better drawing across screens of different sizes |
| 2026 | V2.27: 64-bit, the Faces show with its route editor, light flares, much faster drawing |
| 2026 | V2.28: choose your color, clearer settings, code rain in the preview, faster fill and clear, 40 FPS, new Faces route |
| 2026 | V2.30: the rain as in the first film, with its own settings tab; sharp on scaled screens; the rain writes the Faces picture |

The original website from 1999 to 2002 is preserved at
[peterparker2k.github.io/matrix2k/thornbush](https://peterparker2k.github.io/matrix2k/thornbush/),
with the (old) news, the (closed) forum and all old downloads.

## Build

GitHub builds every change. The finished file is attached to each run on the
[Actions](https://github.com/peterparker2k/matrix2k/actions) tab.

To build it yourself, you need [Code::Blocks](https://www.codeblocks.org/) with
MinGW-w64 (64-bit).

- **Code::Blocks:** open `ScreenSaver.cbp`, choose the target *Win32 Release*
  and build.
- **Command line:** set the path to your MinGW folder in the `set MINGW=` line
  of `build.bat`, then run it.

Both create `Release\matrix_reloaded.scr`.

## Source

| File | What it does |
|---|---|
| `src/Matrix/Show.cpp` | the shows and their order |
| `src/Matrix/Screen.cpp` | character grid, brightness levels, flares, drawing |
| `src/Matrix/FaceCamera.h` | camera route of the Faces show |
| `src/Matrix/FilmRain.h` | the code rain as in the film |
| `src/Matrix/StringLine.cpp` | one column of the 1999 rain |
| `src/Matrix/Registry.cpp` | saved settings |
| `src/FacesPage.h` | route editor in the settings |
| `src/RainPage.h` | Rain tab of the settings |
| `src/ScreensaverApp.cpp` | start, monitors, settings dialog |
| `res/` | dialogs, icon, glyph images and sounds |

## License

GNU General Public License, version 2. See [LICENSE](LICENSE).

This is a fan project. It is not connected with the makers of the Matrix films.