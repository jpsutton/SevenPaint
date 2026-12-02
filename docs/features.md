# Features

SevenPaint follows Paint from Windows 7. This page lists what it has, what it
adds on Linux, and where it differs from the original.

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

## Linux additions

- **Theme:** View › Theme › Auto, Light or Dark. Auto follows the desktop's
  colour scheme, live.
- **From scanner or camera** runs SANE's `scanimage` in place of WIA, and
  **Send in e-mail** runs `xdg-email`.
- **Set as desktop background** uses the wallpaper portal and falls back to
  GNOME's `gsettings`.

## Settings

Settings live in `~/.config/sevenpaint/settings.ini` and use linpaint's keys, so
linpaint's settings and recent pictures carry over on the first start.

SevenPaint draws Paint's own title bar. The desktop still moves, resizes and
snaps the window. To use the desktop's window frame instead, set
`CustomTitleBar=false` under `[View]`, or start SevenPaint with
`SEVENPAINT_NATIVE_DECORATIONS=1`.

The UI uses Segoe UI when it is installed and the bundled Selawik otherwise.
Text uses the bundled Carlito.

## Command line

```bash
sevenpaint [FILE]
sevenpaint --convert IN OUT [png|jpeg|bmp24|bmp8|bmp4|bmp1|gif|tiff]
```

`--convert` re-saves an image without opening a window, with the same encoders
as **Save as**.

## Differences from Windows 7 Paint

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
