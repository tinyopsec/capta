<div align="center">

<h1>capta</h1>

---

<img src="https://raw.githubusercontent.com/tinyopsec/assets/main/capta/capta.png" width="400"/>

<br/>

[![MIT](https://img.shields.io/badge/license-MIT-a78bfa?style=flat-square&labelColor=0d1117)](LICENSE)
[![C99](https://img.shields.io/badge/C-c99-6ee7f7?style=flat-square&logo=c&logoColor=6ee7f7&labelColor=0d1117)](capta.c)
[![Linux](https://img.shields.io/badge/Linux-X11-f472b6?style=flat-square&logo=linux&logoColor=f472b6&labelColor=0d1117)](https://www.x.org/)
[![Imlib2](https://img.shields.io/badge/Imlib2-rendering-a78bfa?style=flat-square&labelColor=0d1117)](#installation)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-6ee7f7?style=flat-square&labelColor=0d1117)](#contributing)

---

</div>

**capta** is a minimal, fast screenshot utility for X11. No daemons, no config files, no GUI overhead.

## Features

- Full-screen capture
- Focused window capture
- Interactive region or window selection with a crosshair cursor
- Capture delay (useful for menus and tooltips)
- Image quality control from 1 to 100
- Auto-generated timestamped filenames when no output path is given

## Installation

Requires **libX11** and **Imlib2** development headers.

```sh
git clone --depth 1 https://github.com/tinyopsec/capta
cd capta
make
sudo make install
```

## Usage

```
capta [-s] [-u] [-d sec] [-q 1-100] [file]
```

| Flag | Description |
|------|-------------|
| `-s` | Select a region or window with the mouse |
| `-u` | Capture the currently focused window |
| `-d sec` | Delay `sec` seconds before capturing |
| `-q num` | Image quality 1-100 (default 75) |
| `file` | Output path; auto-named if omitted |

### Examples

```sh
capta                        # full screen, auto-named
capta screenshot.png         # full screen to a file
capta -s                     # select a region
capta -s -q 95 region.jpg    # select, high quality JPEG
capta -u window.png          # focused window
capta -d 3                   # 3-second delay, then full screen
capta -d 2 -s capture.png    # delay then select
```

## How It Works

1. `parseargs()` parses the CLI flags.
2. `initx()` connects to the X display and sets up the Imlib2 context.
3. If a delay was requested, capta sleeps for it.
4. capta grabs the image using one of three strategies:
   - `grabfull()`: full-screen capture via `imlib_create_image_from_drawable` on the root window
   - `grabfocused()`: finds the focused window with `XGetInputFocus`, then hands off to `grabwin()`
   - `grabsel()`: grabs the pointer and draws an XOR rubber-band selection, then calls `grabwin()` on a window or crops to the selected rectangle
5. `saveimg()` writes the result out with `imlib_save_image_with_error_return`.

A drag smaller than 2x2 px in selection mode captures the window under the cursor rather than a region.

## Source Layout

| File | Contents |
|------|----------|
| `capta.c` | main logic: argument parsing, grab strategies, entry point |
| `imlib.c` | X11 init and Imlib2 save wrapper |
| `imlib.h` | shared display/screen globals and function declarations |
| `Makefile` | build, install, clean targets |
| `LICENSE` | MIT |

## Contributing

Patches and bug reports are welcome. Keep C99, avoid extra dependencies, avoid dynamic allocation where unnecessary.

```sh
make clean && make
```
