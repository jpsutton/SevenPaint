# SevenPaint

Windows 7 Paint, re-implemented in C++20 and Qt 6. It runs on Linux and has
best-effort builds for Windows and macOS.

![SevenPaint with a drawing of a house on a hill](docs/screenshots/sevenpaint-light.png)

SevenPaint aims to look and behave like the Paint that shipped with Windows 7:
the same ribbon, the same tools with the same sizes, the same 23 shapes, palette,
zoom steps and keyboard shortcuts. The picture above was drawn with its own
brushes and shapes.

It follows the desktop's light or dark theme:

![SevenPaint in the dark theme](docs/screenshots/sevenpaint-dark.png)

## Where it comes from

SevenPaint is a fork of [linpaint](https://github.com/Thingybob8055/linux-paint)
by Akshay Gopinath. linpaint is a GTK 3 and cairo re-implementation of Windows 7
Paint, written in C. Its author recovered the behaviour SevenPaint relies on
(tool sizes, shape geometry, palette, settings) from the original program;
[How the original was analysed](#how-the-original-was-analysed) has the details.

SevenPaint ports that work to Qt 6 so that it can also run on Windows and macOS,
and puts more effort into matching the original's look. If you'd rather have a
native GTK app on Linux, use [linpaint](https://github.com/Thingybob8055/linux-paint).

## Installing

Download SevenPaint from the [Releases page](https://github.com/jpsutton/SevenPaint/releases/latest):

| Platform | Download |
| --- | --- |
| Linux | `sevenpaint-<version>-x86_64.AppImage`, or `-aarch64.AppImage` for 64-bit ARM. Needs glibc 2.39 or newer (Ubuntu 24.04, Debian 13, Fedora 40 or newer, Arch). |
| Linux (Flatpak) | `sevenpaint-<version>-x86_64.flatpak` |
| Arch Linux | `sevenpaint-<version>-1-x86_64.pkg.tar.zst`, or the [jpsutton pacman repository](#arch-linux) |
| Windows | `sevenpaint-<version>-windows-x64.zip` (Windows 10 or 11, 64-bit) |
| macOS | `sevenpaint-<version>-macos-arm64.dmg` (Apple silicon, macOS 14.4 or newer) |

Linux is the main platform. The Windows and macOS builds are best effort: every
release builds and tests them, but they get less hands-on use. They are signed
with SevenPaint's own certificate, not one bought from Microsoft or Apple, so
both systems warn you the first time you open them.

SevenPaint doesn't check for updates itself. Pacman keeps the Arch package up to
date and the macOS install script updates when you run it again; for the other
downloads, get the new release from the Releases page.

### macOS

The easiest way to install or update is the install script. It downloads the
latest release, checks it against the release's `SHA256SUMS` and SevenPaint's
signing certificate, and copies SevenPaint into `/Applications` (or
`~/Applications` if `/Applications` isn't writable):

```sh
curl -fsSL https://raw.githubusercontent.com/jpsutton/SevenPaint/main/scripts/install-macos.sh | bash
```

Files downloaded with `curl` aren't quarantined, so SevenPaint opens without a
Gatekeeper prompt. Run the same command again to update. Set
`SEVENPAINT_INSTALL_DIR` to install somewhere else.

If you download the `.dmg` in a browser instead, macOS says Apple could not
verify that SevenPaint is free of malware. After the first attempt to open it,
go to **System Settings › Privacy & Security** and click **Open Anyway**. Or
clear the quarantine from a terminal:

```sh
xattr -dr com.apple.quarantine /Applications/SevenPaint.app
```

### Windows

Unzip the folder anywhere and run `SevenPaint.exe`. If SmartScreen says
"Windows protected your PC", click **More info**, then **Run anyway**.

### Linux

Make the AppImage executable and run it:

```bash
chmod +x sevenpaint-*-x86_64.AppImage
```

```bash
./sevenpaint-*-x86_64.AppImage
```

The Flatpak bundle installs for the current user and takes the KDE runtime from
Flathub:

```bash
flatpak install --user sevenpaint-*-x86_64.flatpak
```

```bash
flatpak run io.github.jpsutton.SevenPaint
```

### Arch Linux

SevenPaint is in the signed [jpsutton pacman repository](https://github.com/jpsutton/arch-repo),
which also has the setup instructions.

```bash
curl -fsSLO https://jpsutton.github.io/arch-repo/setup.sh
bash setup.sh --install sevenpaint
```

### NixOS

```bash
nix-build      # ./result/bin/sevenpaint
```

### Checking a download

Every release file comes with a GPG signature, and the release includes a
signed `SHA256SUMS`. The release key is
[`packaging/sevenpaint-signing-key.asc`](packaging/sevenpaint-signing-key.asc),
fingerprint `B62D A8DF 7387 C03A 7EC7  39D3 81A9 A985 E693 46B5`.

```bash
gpg --import sevenpaint-signing-key.asc
```

```bash
gpg --verify SHA256SUMS.sig SHA256SUMS && sha256sum --check --ignore-missing SHA256SUMS
```

`SevenPaint.app` and `SevenPaint.exe` are also code-signed with
[`packaging/sevenpaint-codesign.crt`](packaging/sevenpaint-codesign.crt), a
self-signed certificate for "SevenPaint (jpsutton)" with SHA-256 fingerprint
`F8:65:AB:1A:F2:92:83:1B:68:F6:69:3F:05:DA:2E:C5:AD:2C:7D:91:4F:49:4B:B7:BB:A7:05:AB:83:26:67:02`.

## What's in it

- **Ribbon:** the File menu, Home and View tabs, the Text tab while you type,
  and the quick access toolbar (Save, Undo, Redo) in Paint's own title bar.
- **Clipboard:** Paste, Paste from, Cut, Copy. Pasting a larger image grows the canvas.
- **Image:** rectangular and free-form selection, Select all, Invert selection,
  Delete, Transparent selection, Crop, Resize and Skew, Rotate and Flip, Invert
  colours. They apply to the selection when there is one.
- **Selections:** move, stretch with 8 handles, nudge with the arrow keys,
  Ctrl-drag to copy, Shift-drag to smear.
- **Tools:** Pencil, Fill, Text, Eraser (both modes), Colour picker and Magnifier.
- **Brushes:** Brush, Calligraphy 1 and 2, Airbrush, Oil, Crayon, Marker,
  Natural pencil and Watercolor.
- **Shapes:** all 23. They stay live after drawing: move, resize, rotate, flip,
  and change the outline and fill (7 media each) before you commit them.
- **Colours:** Colour 1 and 2 (the right mouse button draws with colour 2), the
  20-colour palette and 10 custom slots from Edit colours.
- **Text:** font, size, bold, italic, underline, strikethrough, and an opaque
  or transparent background.
- **View:** zoom from 12.5% to 800%, rulers, gridlines, status bar, full screen
  and the thumbnail window.
- **Files:** PNG, JPEG, BMP (24-bit, 256, 16 colours and monochrome), GIF, ICO
  and TIFF (TIFF needs Qt's image formats plugin), Print and Print preview, Set
  as desktop background, Properties, recent pictures and drag-and-drop.
- **Undo:** 50 levels.

### Linux additions

- **Theme:** View › Theme › Auto, Light or Dark. Auto follows the desktop's
  colour scheme, live.
- **From scanner or camera** runs SANE's `scanimage` in place of WIA, and
  **Send in e-mail** runs `xdg-email`.
- **Set as desktop background** uses the wallpaper portal and falls back to
  GNOME's `gsettings`.

### Settings

Settings live in `~/.config/sevenpaint/settings.ini` and use linpaint's keys, so
linpaint's settings and recent pictures carry over on the first start.

SevenPaint draws Paint's own title bar. The desktop still moves, resizes and
snaps the window. To use the desktop's window frame instead, set
`CustomTitleBar=false` under `[View]`, or start SevenPaint with
`SEVENPAINT_NATIVE_DECORATIONS=1`.

The UI uses Segoe UI when it is installed and the bundled Selawik otherwise.
Text uses the bundled Carlito.

### Command line

```bash
sevenpaint [FILE]
sevenpaint --convert IN OUT [png|jpeg|bmp24|bmp8|bmp4|bmp1|gif|tiff]
```

`--convert` re-saves an image without opening a window, with the same encoders
as **Save as**.

### Differences from Windows 7 Paint

On purpose:

- Help opens the About box; there is no help file.
- The Flatpak can't scan (`scanimage` isn't in its runtime), and inside the
  sandbox only the wallpaper portal can change the desktop background.

Approximated:

- The ribbon icons and the artistic media textures are drawn by SevenPaint,
  not copied from Windows, so they look similar, not identical.
- Gridline spacing per zoom level and the default canvas size are close to the
  original but not exact.
- Text formatting applies to the whole text box.

Not implemented: OLE embedding, tablet pressure and touch gestures,
crash-recovery autosave, ribbon keytips, customising the quick access toolbar,
and the print scaling options (a large image is always shrunk to fit the page).

## Building from source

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

```bash
sudo cmake --install build      # /usr/local/bin/sevenpaint, desktop entry and icon
```

### Tests

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

The tests compare SevenPaint's output with images made by linpaint: pixel for
pixel where that is possible (the BMP and GIF encoders, for example), and within
a tolerance where the rasterisers differ (anti-aliased shapes, text). The
`app_selftest` test runs linpaint's whole self-test sequence through the real
app.

## How the original was analysed

This analysis is linpaint's, by Akshay Gopinath; its scripts are in [`re/`](re).
No Microsoft code or images are in this repository.

1. **PE resources.** The 802 bitmaps, 36 cursors, 152 icons, the compiled ribbon
   (`UIFILE`) and 16 PNG media textures were listed and extracted
   (`re/extract.py`).
2. **Symbols.** The public PDB from Microsoft's symbol server supplied about
   2,100 class and method names (`CPBView::OnZoom800`,
   `CShapeStore::CreateHeart`, `CEraserTool::OnDrag`, …), which map out every
   feature.
3. **Decompilation.** Ghidra, with the PDB applied, decompiled all 4,307
   application functions (`re/DumpAll.java`, `re/DumpSyms.java`).
4. **Data recovery.** Constant tables were read straight from the image
   (`re/rd.py`). The shape geometry was recovered by emulating
   `CShapeStore::Create*` with Unicorn (`re/emu.py`).

Facts used as recovered:

| What | Value |
| --- | --- |
| Default palette | `000000 7F7F7F 880015 ED1C24 FF7F27 FFF200 22B14C 00A2E8 3F48CC A349A4 / FFFFFF C3C3C3 B97A57 FFAEC9 FFC90E EFE4B0 B5E61D 99D9EA 7092BE C8BFE7`, plus 10 custom slots |
| Zoom steps | 12.5, 25, 50, 100, 200, 300, 400, 500, 600, 700, 800 % |
| Pencil / Brush / Calligraphy | 1-2-3-4 / 1-3-5-8 / 3-5-8-10 px |
| Oil, Crayon, Marker, Watercolor / Natural pencil | 8-16-30-40 / 4-6-8-10 px |
| Airbrush / Eraser / Shapes | 4-8-16-24 / 4-6-8-10 / 1-3-5-8 px |
| Largest custom stroke | 50 px (Ctrl +/−) |
| Airbrush | 10 random pixels per tick inside a circle of diameter `(size+1)&~1` (at least 4) |
| Eraser | left button paints colour 2; right button replaces colour 1 with colour 2 only |
| Shapes | exact line, Bézier and arc lists in a −50…50 box |
| Rounded rectangle radius | `min(16px, w/2, h/2)` |
| Shape transform | scale, then rotate, then flip, then translate |
| Saved canvas size | ignored above 5000 px |

## Development and releases

Changes go through two branches:

1. Each fix or feature gets its own branch, cut from `staging`, and a pull
   request into `staging`. Only the quick static checks run on it
   (`scripts/ci/check.sh`: shellcheck, the desktop entry, the AppStream
   metadata, the version, and actionlint).
2. When `staging` holds what the next release should have, bump the version in
   `CMakeLists.txt` (`project(sevenpaint VERSION x.y.z ...)`, plus the matching
   `<release>` in the metainfo and `default.nix`) and open one pull request from
   `staging` into `main`. It runs the static checks, a Linux build with the
   tests, and the `build` workflow: the AppImages, the Arch package, the
   Flatpak, and the Windows and macOS builds, each tested on its own OS, plus a
   check that every platform drew the same pixels. The x86_64 AppImage and the
   Arch package must build; the rest are best effort.
3. Merge it with **Create a merge commit**. The `release` workflow then takes
   that pull request's build without rebuilding, signs it, tags `v<version>`,
   publishes the GitHub Release and tells
   [jpsutton/arch-repo](https://github.com/jpsutton/arch-repo) to pick up the
   new package.

The release workflow uses these repository secrets:

| Secret | What it is |
| --- | --- |
| `SEVENPAINT_GPG_KEY` | The armored GPG private key (no passphrase) that signs every file and `SHA256SUMS` |
| `SEVENPAINT_CODESIGN_P12` | The code-signing certificate and its key, as a base64 PKCS#12 file. Signs the macOS app (`codesign`) and `SevenPaint.exe` (Authenticode, with `osslsigncode`). |
| `SEVENPAINT_CODESIGN_PASSWORD` | The PKCS#12 file's password |
| `ARCH_REPO_DISPATCH_TOKEN` | A fine-grained token with Actions: read and write on `jpsutton/arch-repo`, to start its publish workflow |

The public halves are in `packaging/`. Keep the private keys: a new code-signing
certificate changes the macOS app's identity, so the install script would refuse
it until it is updated too.

`release.yml` also has a manual dry run (Actions › release › Run workflow). It
signs the newest build of the chosen branch and uploads the result as an
artifact, without tagging or releasing.

## License

linpaint, which SevenPaint is built on, has not chosen a license yet, so for now
SevenPaint has none either. This will be settled with linpaint's author before
SevenPaint is licensed.

The bundled fonts, [Carlito](resources/fonts/OFL-Carlito.txt) and
[Selawik](resources/fonts/OFL-Selawik.txt), are under the SIL Open Font License 1.1.

Windows and Paint are trademarks of Microsoft. SevenPaint is an independent
re-implementation and is not affiliated with or endorsed by Microsoft. It
contains no Microsoft code or images.
