# Calculator

A clean, simple calculator for Linux with a familiar layout, written in Qt and C++. It follows the light or dark style and the accent color of KDE Plasma, GNOME and other desktops.

![The standard calculator with its history](screenshots/standard.png)

| Scientific | Programmer | Graphing |
|---|---|---|
| ![The scientific calculator](screenshots/scientific.png) | ![The programmer calculator](screenshots/programmer.png) | ![A graph](screenshots/graphing.png) |

- **Calculators:** Standard, Scientific, Programmer, Expression (type a whole calculation at once), Graphing, Statistics and Date
- **Graphs** of equations and inequalities, with sliders for letters such as the a in `y = a*x^2`, the exact zeros, intersections, highest and lowest points, and pictures to copy or save
- **Converters:** volume, length, weight, temperature, energy, area, speed, time, power, data, pressure and angle
- History, memory, undo and redo, a library of constants, and six keys for constants of your own
- Runs natively on Wayland, and on X11
- 81 languages and regional variants. It starts in your desktop's language, and Settings has a list to pick another one. The translations were made with the help of AI, so [corrections](CONTRIBUTING.md#translating-the-app) by native speakers are welcome.

## Install

**Not sure which one you need?** Open a terminal, paste this line and press Enter. It finds out which distro you have, installs the right version and adds Calculator to your start menu:

```bash
curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

It may ask for your password to install FUSE if your distro came without it. If the terminal says that `curl` was not found, use the command for your distro below. You can read [the script](install.sh) first.

### By distro

These install the AppImage and a start menu entry for your user, on x86_64 and ARM64.

**Debian 13, Ubuntu 24.04, Linux Mint 22, Pop!_OS 24.04** and newer

```bash
sudo apt update && sudo apt install -y curl fuse3 && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**Fedora**, and **RHEL, AlmaLinux and Rocky Linux 10**

```bash
sudo dnf install -y curl fuse3 && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**openSUSE Leap 16 and Tumbleweed**

```bash
sudo zypper --non-interactive install curl fuse3 && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**Arch Linux, Manjaro, EndeavourOS, CachyOS**

```bash
sudo pacman -S --needed --noconfirm curl fuse3 && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**NixOS**

```bash
nix --extra-experimental-features 'nix-command flakes' profile install nixpkgs#appimage-run && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**Void Linux**

```bash
sudo xbps-install -Sy curl fuse3 && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

**Gentoo**

```bash
sudo emerge --noreplace net-misc/curl sys-fs/fuse && curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
```

On older distros and on Alpine Linux, the AppImage does not run (it needs glibc 2.39), so the script installs the Flatpak instead.

### Update

When there is a new version, an update button appears at the top of the window. Click it, and the AppImage downloads the new version and replaces itself. To update the Flatpak, run the install command again.

### Uninstall

```bash
curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh -s -- --uninstall
```

### Other downloads

The [releases](https://github.com/wheat32/qt-calc/releases/latest) have the AppImage, the Flatpak and the plain program, each for x86_64 and ARM64.

## Keyboard

The keys are those of the Windows calculator, on any keyboard layout and with the numpad.

| Where | Keys |
|---|---|
| Everywhere | `Alt+1` to `Alt+7` the modes, `Alt+H` the menu, `Alt+Up` and `Alt+Down` keep on top on and off, `Ctrl+C` and `Ctrl+V` copy and paste |
| History and memory | `Ctrl+H` show the history, `Ctrl+Shift+D` clear it, `Ctrl+M` store, `Ctrl+R` recall, `Ctrl+P` add, `Ctrl+Q` subtract, `Ctrl+L` clear the memory |
| Calculators | `Enter` or `=`, `Esc` clear, `Delete` clear the entry, `F9` change the sign, `%`, `@` square root, `Q` square, `R` one divided by x, `Ctrl+Z` and `Ctrl+Y` undo and redo |
| Scientific | `S` `O` `T` sin, cos and tan (`U` `I` `J` sec, csc and cot), with `Shift` the inverse and with `Ctrl` the hyperbolic one, `^` power, `#` cube, `B` cube root, `!` factorial, `L` log, `Shift+L` log to base y, `N` ln, `Ctrl+N` e to the x, `G` 2 to the x, `Ctrl+G` 10 to the x, `P` π, `E` e, `X` exponent, `D` Mod, `\|` absolute value, `[` and `]` round down and up, `M` to degrees, minutes and seconds, `Ctrl+D` back to degrees, `Shift+R` random number, `V` scientific notation, `F3` `F4` `F5` gradians, degrees and radians |
| Programmer | `A` to `F`, `&` AND, `\|` OR, `^` XOR, `~` NOT, `.` NAND, `\` NOR, `<` and `>` shift, `%` remainder, `F5` to `F8` hexadecimal, decimal, octal and binary, `F2` `F3` `F4` `F12` 64, 32, 16 and 8 bits |
| Graphing | `Ctrl++` and `Ctrl+-` zoom, `Ctrl+0` reset the view, `Ctrl+S` save a picture. In a graph that was clicked, the arrow keys move it and `Ctrl+C` copies a picture |

## Build

You need CMake, Ninja, a C++23 compiler, Qt 6.5 or newer (with SVG and the Linguist tools), MPFR and GMP.

Some distros package Qt's Wayland support separately (`qt6-wayland` on Debian and Ubuntu, `qt6-qtwayland` on Fedora). Without it, your build runs through XWayland. The AppImage and the Flatpak need nothing extra.

```bash
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build && ./build/qt-calc
```

`./build-appimage.sh` and `./build-flatpak.sh` build the packages into `dist/`. See [CONTRIBUTING.md](CONTRIBUTING.md) to help or to translate the app.

## Credits and license

The interface icons are [Bootstrap Icons](https://icons.getbootstrap.com) ([MIT](src/assets/LICENSE-bootstrap-icons)). Calculator is licensed under the [GPL-3.0](LICENSE).
