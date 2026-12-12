<h1 align="center">QQQWM</h1>

<p align="center">
  <strong>A small Wayland compositor written in C</strong>
</p>

<p align="center">
  <img alt="C" src="https://img.shields.io/badge/C-11-blue"/>
  <img alt="Wayland" src="https://img.shields.io/badge/Wayland-native-1a73e8"/>
  <img alt="wlroots" src="https://img.shields.io/badge/wlroots-0.20-purple"/>
  <img alt="License" src="https://img.shields.io/badge/license-MIT-green"/>
</p>

---

## About

QQQWM is a lightweight floating/tiling-adjacent Wayland compositor written in C.
It creates one centered default-sized window for each XDG top-level surface,
provides focus follows mouse, and supports moving and resizing windows with
the mouse.

The project uses [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots),
XDG Shell, and XKB.

## Features

- Focus follows mouse
- Configurable keyboard and mouse bindings
- Multiple XKB keyboard layouts
- Farbfeld wallpaper support
- Move and resize windows with the mouse
- Configurable window size, cursor, and keyboard repeat
- Small C codebase

## Requirements

- Wayland
- `wayland-protocols`
- `wayland-scanner`
- wlroots 0.20
- libinput
- libxkbcommon
- Meson and Ninja
- GCC or Clang
- A POSIX-compatible system

For Arch Linux:

```bash
sudo pacman -S wayland wayland-protocols wlroots libinput libxkbcommon meson ninja gcc
```

## Build and install

```bash
git clone https://github.com/nosayyy/qqqwm.git
cd qqqwm

meson setup build
meson compile -C build
sudo meson install -C build
```

To build and run it directly from the source directory:

```bash
meson setup build
meson compile -C build
./build/qqqwm
```

## Run

`XDG_RUNTIME_DIR` must be set:

```bash
export XDG_RUNTIME_DIR=/run/user/$(id -u)
exec qqqwm
```

The same commands can be used from a login shell or session launcher.

## Configuration

QQQWM reads configuration from:

1. `$XDG_CONFIG_HOME/qqqwm/config`, when `XDG_CONFIG_HOME` is set
2. `$HOME/.config/qqqwm/config`, otherwise

Create the file:

```bash
mkdir -p ~/.config/qqqwm
$EDITOR ~/.config/qqqwm/config
```

The format is one `key = value` or `bind = ...` entry per line.
Blank lines and comments beginning with `#` are ignored.
If the file is missing, QQQWM uses the defaults below.

### General settings

| Key | Default | Description |
|---|---:|---|
| `def_w` | `800` | Default window width |
| `def_h` | `600` | Default window height |
| `min_w` | `100` | Minimum window width |
| `min_h` | `80` | Minimum window height |
| `repeat_rate` | `25` | Keyboard repeat rate |
| `repeat_delay` | `600` | Keyboard repeat delay in milliseconds |
| `cursor_theme` | unset | Cursor theme name |
| `cursor_size` | `24` | Cursor size |
| `wallpaper` | `.config/wall.ff` | Farbfeld wallpaper path |

Integer values are validated against the ranges implemented in `config.c`.
Invalid integers keep the current/default value.

### Keyboard settings

| Key | Default | Description |
|---|---|---|
| `xkb_rules` | unset | XKB rules |
| `xkb_model` | unset | XKB keyboard model |
| `xkb_layout` | `us,ru` | Comma-separated keyboard layouts |
| `xkb_variant` | unset | Layout variant |
| `xkb_options` | `grp:alt_shift_toggle` | XKB options |

Example:

```ini
xkb_layout = us,ru
xkb_options = grp:alt_shift_toggle
repeat_rate = 40
repeat_delay = 400
```

### Bindings

Bindings use this syntax:

```text
bind = modifier+modifier+key action [argument]
bind = modifier+button action
```

Supported modifiers:

- `alt`
- `logo` or `super`
- `shift`
- `ctrl` or `control`

Actions:

| Action | Argument | Description |
|---|---|---|
| `spawn` | shell command | Run a command through `/bin/sh -c` |
| `kill` | none | Close the focused window |
| `quit` | none | Quit QQQWM |
| `move` | none | Move the focused window with the mouse |
| `resize` | none | Resize the focused window with the mouse |

Keys may be XKB key names such as `Return`, `q`, or `Escape`.
Mouse buttons may be named `left`, `middle`, or `right`, or specified as
Linux input button numbers.

Default bindings:

```ini
bind = logo+Return spawn foot
bind = logo+q kill
bind = logo+e quit
bind = logo+left move
bind = logo+right resize
```

When at least one `bind` line is present, those bindings replace all defaults.
For example:

```ini
bind = super+Return spawn kitty
bind = super+d spawn sh -c 'dmenu_run'
bind = super+q kill
bind = super+e quit
bind = super+left move
bind = super+right resize
bind = super+middle resize
```

## Complete configuration example

```ini
# Window geometry
def_w = 1000
def_h = 700
min_w = 300
min_h = 200

# Keyboard
xkb_layout = us,ru
xkb_variant =
xkb_options = grp:alt_shift_toggle
repeat_rate = 40
repeat_delay = 400

# Cursor and wallpaper
cursor_theme = Adwaita
cursor_size = 24
wallpaper = .config/wall.ff

# Bindings
bind = logo+Return spawn foot
bind = logo+d spawn fuzzel
bind = logo+q kill
bind = logo+e quit
bind = logo+left move
bind = logo+right resize
```

An absolute wallpaper path may also be used:

```ini
wallpaper = /home/user/Pictures/wall.ff
```

## Farbfeld wallpaper

The wallpaper must use the
[Farbfeld](https://tools.suckless.org/farbfeld/) format.
A relative path is resolved under `$HOME`; an absolute path is used directly.

Convert a PNG with `ffmpeg` if Farbfeld support is available:

```bash
mkdir -p ~/.config
ffmpeg -i wallpaper.png ~/.config/wall.ff
```

The image is cropped around its center and scaled to cover the monitor.
Only the first output is used; additional monitor outputs are ignored.

## Project structure

```text
.
├── meson.build
├── LICENSE.md
└── src
    ├── main.c      — compositor startup
    ├── config.c    — configuration-file loading
    ├── input.c     — keyboard, mouse, and bindings
    ├── client.c    — XDG top-level surfaces
    ├── output.c    — outputs and Farbfeld wallpaper
    ├── utils.c     — process and error helpers
    └── common.h    — shared types and declarations
```

## Limitations

- Only one physical monitor is supported
- Additional monitor outputs are ignored
- No built-in panel or taskbar
- No workspace model
- New top-level windows are centered at their initial/default size
- Only XDG top-level surfaces are managed; layer-shell surfaces are not

## License

QQQWM is distributed under the MIT License.
See [LICENSE.md](LICENSE.md) for details.
