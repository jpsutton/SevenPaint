# Building from source

Requirements: CMake 3.21 or newer, a C++20 compiler, and Qt 6.8 or newer with
the Widgets, PrintSupport and Svg modules (and DBus on Linux).

| Distro | Build dependencies |
| --- | --- |
| Arch, Manjaro, EndeavourOS | `sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-svg qt6-imageformats` |
| Fedora | `sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtsvg-devel qt6-qtimageformats` |
| Debian 13, Ubuntu 25.04 or newer | `sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-svg-dev qt6-image-formats-plugins` |
| NixOS | `nix-shell` (see `shell.nix`) |

Ubuntu 24.04 ships Qt 6.4, which is too old; use the AppImage there, or Qt from
the [Qt online installer](https://www.qt.io/download-qt-installer-oss).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/sevenpaint
```

On NixOS, `nix-build` builds the package into `./result/bin/sevenpaint`.

```bash
sudo cmake --install build      # /usr/local/bin/sevenpaint, desktop entry and icon
```

## Tests

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

The tests compare SevenPaint's output with images made by linpaint: pixel for
pixel where that is possible (the BMP and GIF encoders, for example), and within
a tolerance where the rasterisers differ (anti-aliased shapes, text). The
`app_selftest` test runs linpaint's whole self-test sequence through the real
app.
