# SevenPaint

Paint from Windows 7, for Linux. SevenPaint looks and works like the
original: the same ribbon, tools, brushes, shapes, colours and shortcuts.
Windows and macOS builds are also available, on a best-effort basis.

![SevenPaint with a drawing of a house on a hill](docs/screenshots/sevenpaint-light.png)

It follows your desktop's light or dark theme:

![SevenPaint in the dark theme](docs/screenshots/sevenpaint-dark.png)

## Install

Download SevenPaint from the [Releases page](https://github.com/jpsutton/SevenPaint/releases/latest):

| Platform | Download |
| --- | --- |
| Linux | `sevenpaint-<version>-x86_64.AppImage`, or `-aarch64.AppImage` for 64-bit ARM. Needs glibc 2.39 or newer (Ubuntu 24.04, Debian 13, Fedora 40 or newer, Arch). |
| Linux (Flatpak) | `sevenpaint-<version>-x86_64.flatpak` |
| Arch Linux | the [jpsutton pacman repository](#arch-linux), or `sevenpaint-<version>-1-x86_64.pkg.tar.zst` |
| Windows | `sevenpaint-<version>-windows-x64.zip` (Windows 10 or 11, 64-bit) |
| macOS | `sevenpaint-<version>-macos-arm64.dmg` (Apple silicon, macOS 14.4 or newer) |

The Windows and macOS builds are signed with SevenPaint's own certificate, not
one bought from Microsoft or Apple, so both systems warn you the first time you
open them. [Checking a download](docs/verifying-downloads.md) explains how to
verify any file from a release.

### Linux

Make the AppImage executable and run it:

```bash
chmod +x sevenpaint-*-x86_64.AppImage
```

```bash
./sevenpaint-*-x86_64.AppImage
```

Or install the Flatpak bundle (it takes the KDE runtime from Flathub):

```bash
flatpak install --user sevenpaint-*-x86_64.flatpak
```

### Arch Linux

SevenPaint is in the signed [jpsutton pacman repository](https://github.com/jpsutton/arch-repo),
which also has the setup instructions. Pacman keeps it up to date.

```bash
curl -fsSLO https://jpsutton.github.io/arch-repo/setup.sh
bash setup.sh --install sevenpaint
```

### macOS

The easiest way to install or update is the install script. It downloads the
latest release, checks it against the release's checksums and SevenPaint's
signing certificate, and copies SevenPaint into `/Applications`:

```sh
curl -fsSL https://raw.githubusercontent.com/jpsutton/SevenPaint/main/scripts/install-macos.sh | bash
```

Files downloaded with `curl` aren't quarantined, so SevenPaint opens without a
Gatekeeper prompt. Run the same command again to update.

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

### Updates

SevenPaint doesn't check for updates itself. On Arch, pacman updates it; on
macOS, run the install script again. Otherwise, download the new release.

## Using SevenPaint

If you've used Paint in Windows 7, you already know how. Everything is where it
was: Paste and Select, the nine brushes, the 23 shapes (which you can still move,
resize and restyle after drawing them), text, the colour palette, zoom, rulers
and gridlines, and the same keyboard shortcuts.

A few extras:

- **Dark theme.** View › Theme chooses Auto, Light or Dark. Auto follows your
  desktop.
- **Window frame.** SevenPaint draws Paint's own title bar. To use your
  desktop's frame instead, set `CustomTitleBar=false` under `[View]` in
  `~/.config/sevenpaint/settings.ini`.
- **Coming from linpaint?** Your settings and recent pictures carry over on the
  first start.

[Features](docs/features.md) has the full list, and where SevenPaint differs
from the original.

## Credits

SevenPaint is a fork of [linpaint](https://github.com/Thingybob8055/linux-paint)
by Akshay Gopinath. linpaint re-implements Windows 7 Paint in GTK 3, and its
author worked out how the original behaves: the tool sizes, the shape
geometry, the palette and more ([how](docs/analysis.md)). SevenPaint moves that
work to Qt 6 so it also runs on Windows and macOS, and puts extra effort into
looking like the original.

**Prefer a GTK app?** Use [linpaint](https://github.com/Thingybob8055/linux-paint).

## More

- [Features](docs/features.md)
- [Checking a download](docs/verifying-downloads.md)
- [Building from source](docs/building.md)
- [How the original was analysed](docs/analysis.md)
- [Development and releases](docs/development.md)

## License

linpaint, which SevenPaint is built on, has not chosen a license yet, so for now
SevenPaint has none either. This will be settled with linpaint's author.

The bundled fonts, Carlito and Selawik, are under the SIL Open Font License 1.1.

Windows and Paint are trademarks of Microsoft. SevenPaint is an independent
re-implementation, not affiliated with or endorsed by Microsoft, and contains
no Microsoft code or images.
