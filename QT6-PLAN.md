# linpaint: Qt 6 + C++ port plan

## 1. Goal and scope

Port linpaint (about 7,100 lines of C on GTK 3, cairo and Pango, with GLib and GDK throughout) to **C++20 + Qt 6**. Remove every GTK, GDK, GLib, cairo and Pango dependency. The goal is **cross-platform consistency**: the same look, behaviour and rendered pixels on Linux, Windows and macOS.

Features that must stay: everything under "Implemented" in `README.md`. This covers the ribbon, all tools, brushes, 23 shapes, selections, text, undo, view options, Auto/Light/Dark theme, all file formats, print, Properties, Resize/Skew, recent files, drag-and-drop, `--convert`, and the self-test.

Out of scope: new features. The exceptions are small fixes of known bugs (section 9) and the platform equivalents of features that are Linux-only today (wallpaper, e-mail, scanner).

## 2. Key decisions

| # | Decision | Reason |
|---|---|---|
| D1 | Store the image as `QImage::Format_ARGB32_Premultiplied`. Draw with `QPainter` (raster engine). | It has the same memory layout as cairo `ARGB32` (native `0xAARRGGBB`, premultiplied), so the raw pixel code ports unchanged. Qt's raster engine is the same code on every OS, which gives consistent output. |
| D2 | Use the Fusion style on every OS, with a custom `QPalette` (light and dark) built from `UiPalette`, plus a QSS sheet for the ribbon. Build the ribbon from custom widgets and do not use a third-party ribbon library. | Native styles differ per OS. Fusion with our own palette looks the same everywhere. |
| D3 | Build and ship with Qt **6.12 LTS**. The minimum supported version is **6.8**, because `QStyleHints::setColorScheme` needs it. CI installs Qt with `jurplel/install-qt-action` (aqtinstall) on all three OSes. | Ubuntu 24.04 ships Qt 6.4, which is too old. |
| D4 | Build with CMake 3.21 or later and Ninja. Remove the `Makefile`. | Standard for Qt 6. Works on all three OSes. |
| D5 | Split the code into three layers. `linpaint_core` links only Qt6::Core and Qt6::Gui and has no widgets. `linpaint_ui` uses Qt6::Widgets and Qt6::PrintSupport. `platform/` holds code for each OS. | Core can be unit-tested headless (`QT_QPA_PLATFORM=offscreen`), and agents can work on it in parallel. |
| D6 | Replace the global `App app` with an `Editor` QObject. It owns the document, tool state, selection and undo, and it emits signals. UI calls (`canvas_redraw`, `update_ui`, `show_text_tab`, `error_dialog`, …) become signals. | Removes the core-to-UI coupling listed in section 10. |
| D7 | Use our own deterministic PRNG (PCG32 or xorshift, with float maths we write ourselves) for textures and the airbrush. Do not use `rand()` or `std::*_distribution`. | glibc and MSVC `rand()` give different values, so textures would differ per OS. |
| D8 | Port the BMP (24/8/4/1-bit) writer, the GIF89a writer and the median-cut quantiser verbatim. Use `QImageWriter` for PNG and JPEG (quality 95, DPI as dots per metre). Use the qtimageformats plugins for TIFF and ICO. Use QtSvg for SVG input. | Keeps the output byte-for-byte the same. Qt cannot write GIF. |
| D9 | Store settings with `QSettings` in IniFormat under `QStandardPaths::AppConfigLocation`. On Linux the file stays at `~/.config/linpaint/settings.ini`. Use the same keys. Parse the legacy `Custom=` list (`;`-separated GKeyFile format) by hand. Keep recent files in `[Recent]` (9 entries), because Qt has no `GtkRecentManager`. | Existing users keep their settings. |
| D10 | Bundle fonts as Qt resources: **Carlito** (OFL, metric-compatible with Calibri) as the default text-tool font, and **Selawik** (OFL, a Segoe UI substitute) as the UI font. | Same metrics and look on every OS. *Open question Q2.* |
| D11 | Draw icons procedurally with `QPainter`, wrapped in a `QIconEngine` that caches pixmaps by (name, size, dark, dpr). Do not convert them to SVG. | Keeps the dark-mode "lift", stays sharp at any HiDPI scale, and repaints when the theme changes. |
| D12 | Keep the app ID `org.linpaint.Paint` and the binary name `linpaint`. | Renaming for Flathub is a separate task (README step 1). |

## 3. Target layout

```
CMakeLists.txt                 top level; options; subdirectories
cmake/                         deployment helpers (windeployqt, macdeployqt, AppImage)
resources/                     fonts, app icon (svg/ico/icns), qss, .rc, Info.plist.in
src/
  core/        -> linpaint_core (static, Qt6::Gui)
    types.h            ToolId, BrushKind, ShapeKind, MediaKind, ThemeMode, limits
    input.h            PointerEvent, KeyEvent, Mods, Button, Key (no Qt event types)
    editor.h/.cpp      Editor QObject: Document, ToolState, Selection, UndoStack, signals
    document.*         QImage, filename, dirty, dpi, monochrome
    undo.*             diff-rect undo stack, 50 levels
    imageops.*         rotate, flip, invert, stretch_skew, crop, set_size, monochrome, rgb<->px
    selection.*        floating selection, Alpha8 masks, transforms
    palette.*          default 20 colours, 10 custom slots
    prng.h
    tools/             tool.h, toolmanager.*, pencil.*, eraser.*, fill.*, picker.*,
                       zoomtool.*, brushtool.*, selecttool.*, shapetool.*, texttool.*
    brush/             media.*, textures.*, airbrush.*
    shapes/            shapetable.*, shapepath.*
    io/                imageio.*, codec_bmp.*, codec_gif.*, quantize.*, convert.*
    settings.*, recent.*
  ui/          -> linpaint_ui (Qt6::Widgets, PrintSupport)
    mainwindow.*, actions.* (ActionId registry, shortcuts)
    ribbon/            ribbon.* (primitives), filemenu.*, qat.*, hometab.*, viewtab.*, texttab.*, galleries.*
    canvasview.*, rulers.*, statusbar.*, thumbnail.*, fullscreen.*
    dialogs/           properties.*, resizeskew.*, editcolors.*, about.*, prompts.*, filedialogs.*
    print.*, clipboard.*, theme.*, icons.*, cursors.*
  platform/    platform.h, platform_linux.cpp, platform_win.cpp, platform_mac.mm
  app/main.cpp         argument parsing, --convert, self-test hook
tests/
  golden/legacy/       reference output from the GTK build (Wave 0)
  golden/qt/           reference output from the Qt build (checked on all OSes)
  fixtures/            input images
  tst_*.cpp            QtTest
legacy-gtk/                    old C sources, for reference only, not built; deleted in Wave 3
```

`src/core/CMakeLists.txt` and `src/ui/CMakeLists.txt` use `file(GLOB_RECURSE … CONFIGURE_DEPENDS)`. Agents then never edit the same source list, which removes the most common merge conflict.

## 4. Contracts frozen in Wave 0

All parallel work codes against these headers. After Wave 0 merges, a header may only change by **adding** to it. Record each addition in section 12 (Changelog) of this file in the same commit.

**`input.h`**
- `struct PointerEvent { QPointF imagePos; Button button; Mods mods; int clickCount; }`. Button is Left or Right. The middle button maps to Right, which keeps the current eraser and zoom behaviour.
- `struct KeyEvent { Key key; Mods mods; QString text; }`. `Key` is our own enum for the keys used: arrows, Home, End, Backspace, Delete, Return, Escape, and letter keys with Ctrl.

**`Tool`** (abstract)

```cpp
virtual void press(const PointerEvent&);
virtual void motion(const PointerEvent&);
virtual void release(const PointerEvent&);
virtual bool key(const KeyEvent&);
virtual void inputMethod(const QString& commit, const QString& preedit);   // default no-op
virtual void cancel();
virtual void commitPending();
virtual void drawOverlay(QPainter&, const ViewTransform&);                // widget space
virtual CursorKind cursorAt(QPointF imagePos);
virtual bool transformLive(SelOp);
```

**`ViewTransform` / `ViewInfo`**: zoom, image-to-widget mapping, visible image rect. CanvasView sets these. Tools read them for hit tolerances (`4/zoom`), the paste position and the zoom-tool preview. This replaces the hard-coded margin of 5 in the text overlay.

**`Editor` signals**

```cpp
imageChanged(QRect);        // empty rect = whole image
imageSizeChanged();
uiStateChanged();           // replaces update_ui
statusChanged();
titleChanged();
textEditingChanged(bool);   // replaces show_text_tab
cursorChanged();
contextMenuRequested(QPointF);
zoomRequested(double, QPointF anchor);
errorRaised(QString);
thumbnailDirty();
```

**`ClipboardPort`**: an interface. `setText`, `text`, `setImage`, `image`, `urls`. The UI injects a `QClipboard` implementation. Tests inject a fake.

**`CursorKind`**: an enum. Values: Pencil, Fill, Picker, Zoom, Cross, IBeam, Move, the four resize directions, and Arrow. The UI maps each value to a `QCursor`. Custom cursors are drawn from icons with hotspots: pencil (2,21), fill (3,19), picker (2,21), zoom (9,9).

**`PlatformServices`**:
- `setWallpaper(path, Fill|Tile|Center)`
- `canSetWallpaper()`
- `sendEmail(path)`
- `canSendEmail()`
- `scan()` returning `QFuture<QImage>`
- `canScan()`
- `systemColorScheme()` and a change notifier

**`ActionId`**: an enum of every command, with a registry `QAction* actions(ActionId)`. Every ribbon button, menu item and shortcut goes through it.

**Ribbon primitives**:
- `RibbonTab`
- `RibbonGroup` (caption)
- `bigButton`, `smallButton`, `menuButton`
- `GalleryPopup`

Wave 0 delivers a minimal working implementation of each, so the tab agents can build on them at once.

## 5. Git workflow for parallel agents

1. Run `git fetch origin` over HTTPS with the `vizius-jps` token (see the global git rules). Create the collector branch `qt6-port` from `origin/staging`. **If the repo has no `staging` branch, ask before you choose a base (Q1).**
2. Each agent works in its own git worktree, on branch `qt6/<agent-id>`, based on `qt6-port` **after Wave 0 has merged**.
3. Agents own the files listed in section 6. Changing a file that another agent owns needs a note in section 12 and must be additive.
4. Merge agent branches into `qt6-port` as each one finishes, and rebuild after each merge. Open one PR, `qt6-port` → `staging`, at the end. This runs the full CI matrix once instead of once per agent.
5. No commits contain AI-attribution trailers.

## 6. Work breakdown

The legacy line references point to `legacy-gtk/` (the old `src/` after Wave 0 moves it).

### Wave 0 — foundation (1 agent, serial, blocks everything else)

**W0: Scaffolding, contracts and baselines**

1. **Capture baselines before you change anything.**
   - Build the GTK app with `make`.
   - Run `LINPAINT_SELFTEST=tests/golden/legacy/selftest xvfb-run ./linpaint`. This writes the PNG sequence.
   - Run `--convert` on the fixtures for every format (png, jpeg, bmp24, bmp8, bmp4, bmp1, gif, tiff). Put the fixtures in `tests/fixtures/`: a photo, a picture with 12 colours, a picture with 300 colours, one with alpha, and a 1×1 image. Save the output in `tests/golden/legacy/convert/`.
   - Optional: take screenshots of the window in light and dark mode for visual reference.
2. Move the old code with `git mv src legacy-gtk`. Remove the `Makefile`.
3. Write the top-level CMake: the targets, `CMAKE_AUTOMOC`/`AUTORCC`, `-Wall -Wextra` (`/W4` on MSVC), `WIN32_EXECUTABLE`, `MACOSX_BUNDLE`, and the test target. Add a CMake/CI lint step that fails if any file under `src/` contains `gtk`, `gdk`, `glib`, `cairo`, `pango`, `GError` or `g_`.
4. Write every header in section 4. Add stubs that compile: an empty window with an empty ribbon and a blank canvas.
5. Write a short `ui/ribbon/ribbon.*` primitives implementation and `actions.h` with the full `ActionId` list taken from `legacy-gtk/main.c`.
6. Write a minimal CI workflow (Linux only) that configures, builds and runs the tests. A10 extends it.
7. **Exit:** `cmake --build` and `ctest` pass on Linux. The contracts merge to `qt6-port`.

### Wave 1 — core and independent modules (10 agents in parallel)

**A1: Document, undo, image ops** — owns `core/document.*`, `undo.*`, `imageops.*`, `palette.*`, and `editor.cpp` except the tool dispatch.
- Port `legacy-gtk/image.c` in full: `rgb_to_px` and `px_to_rgb` (alpha 0 becomes white), the undo diff-rect scan, full-image steps, the 50-level ring, rotate, flip, invert (premultiplied `a-c`), stretch/skew (shear matrix, pad, NEAREST when enlarging, smooth otherwise), crop (fills with colour 2), `set_size`, monochrome (threshold 0.5 on luminance; clears undo).
- Write the default palette and the custom-colour FIFO with de-duplication.
- Tests: compare rotate, flip, invert, crop, set_size and undo/redo **exactly** against the legacy goldens.

**A2: Selection and the select tools** — owns `core/selection.*`, `tools/selecttool.*`.
- Port `legacy-gtk/select.c` and tools.c (rect and free-form select, handles 0–7, Ctrl-copy, Shift-smear, arrow nudge, invert selection, delete, paste-grow, transparent keying at render time, `sel_get_pixels` composited on white).
- Store masks as `Format_Alpha8`. Map the cairo mask operation to a DestinationIn composite. Fill the lasso with `Qt::WindingFill`, with antialiasing off.
- Tests: rect selection exact; lasso within a tolerance; the self-test steps for transparent free-form plus keyboard move.

**A3: Shapes** — owns `core/shapes/*`, `tools/shapetool.*`.
- Rewrite the C99 designated-initialiser table as an ordered C++ array (it is not valid C++).
- Build each `QPainterPath` in unit space, then map it with a `QTransform` (scale → rotate → flip → translate).
- Arc conversion: Qt `arcTo` uses degrees with counter-clockwise positive, so negate the start and sweep angles. Track the "has current point" state yourself (`seg_start`).
- Rounded-rect radius is `min(16, w/2, h/2)`.
- Set `Qt::WindingFill` and `pen.setMiterLimit(5)` (the equivalent of cairo's 10).
- Live editing: tracker handles, endpoints 10 and 11, quarter-turn rotation, flip, re-colour, Shift constraints, polygon close (double-click or snap within `3/zoom+1`), curve stages 0, 1 and 2.
- Tests: 23-shape outline+fill sheet within a tolerance of legacy; exact match against `golden/qt` on all OSes.

**A4: Brush and media engine** — owns `core/brush/*`, `prng.h`, `tools/brushtool.*`.
- 256² Alpha8 value-noise textures, seeded per medium with our own PRNG (D7).
- Per-stroke coverage mask, recomposited from the pre-stroke base each segment.
- Nibs: calligraphy parallelograms at 45° and 135°; marker square cap and miter join; watercolour radial dabs; round nibs for the rest.
- Airbrush: 10 pixels per tick inside a circle of diameter `(size+1)&~1` (minimum 4). The 15 ms timer lives in the tool, using `QTimer`.
- `mediaStroke` and `mediaFill` take a `QPainterPath`. Repeat textures with `QBrush(QImage)` plus `setTransform`.
- Brush preview icons.
- Tests: textures hash the same on all OSes; brush strokes compared against `golden/qt`.

**A5: Tool manager and basic tools** — owns `tools/tool.cpp`, `toolmanager.*`, `pencil.*`, `eraser.*`, `fill.*`, `picker.*`, `zoomtool.*`.
- Tool selection and the previous tool (the picker returns to it); size lists for each tool (README table); Ctrl +/− up to 50 px; dispatch of press, motion, release and key; cancel when the other button is pressed mid-drag.
- Pencil and eraser: Bresenham line with a square nib, writing pixels directly. Eraser modes: left paints colour 2; right replaces colour 1 with colour 2 only.
- Fill: scanline flood fill with exact 32-bit matching, using `std::vector`.
- Picker.
- Zoom tool steps through the presets. Its hover preview uses `CompositionMode_Difference`.
- Tests: pencil, eraser, fill and picker match legacy exactly.

**A6: Text tool** — owns `tools/texttool.*`.
- Replace Pango with `QTextLayout`:
  - Wrap with `WrapAtWordBoundaryOrAnywhere` at width `r.w-4`.
  - Font size is `pt*96/72`.
  - Underline and strike-through apply to the whole box.
  - The box auto-grows; the minimum line height is `size*96/72*1.3`.
  - Opaque background uses colour 2.
- Indices are UTF-16, not UTF-8 bytes. Use `xToCursor`/`cursorToX` for hit testing and up/down movement. Draw the selection with `FormatRange`, **after** the opaque fill (fixes a bug).
- Keys: Backspace, Delete, Return, arrows, Home/End (Ctrl = start/end of text), Escape commits, Ctrl+A/C/X/V through `ClipboardPort`, Shift extends the selection.
- IME: `inputMethod(commit, preedit)` with preedit shown inline. This is new; GTK only had a simple context.
- Tests: editing operations and cursor movement; rendering within a tolerance.

**A7: Image I/O, settings, recent files, `--convert`** — owns `core/io/*`, `settings.*`, `recent.*`, `app/main.cpp` (the argument parsing part).
- Load with `QImageReader` and `setAutoTransform(true)` (EXIF orientation). Flatten onto white. Read DPI, with 96 as the fallback.
- Format from the file extension (legacy `fileio.c:52–65`).
- Port the quantiser, the BMP writer and the GIF writer verbatim, but **zero the unused palette entries** (fixes a bug).
- PNG and JPEG through `QImageWriter`; TIFF and ICO through the plugins. Check `QImageWriter::supportedImageFormats()` at run time, and grey out a format that is missing.
- `--convert IN OUT [FMT]` runs before any window exists. Set `QT_QPA_PLATFORM=offscreen` with `qputenv` before you construct `QGuiApplication`.
- Settings (D9) and the recent-files store.
- Tests: BMP and GIF output **byte-identical** to `golden/legacy/convert`; PNG and JPEG round-trip; the legacy `settings.ini` is parsed correctly.

**A8: Icons, cursors and theme** — owns `ui/icons.*`, `ui/cursors.*`, `ui/theme.*`, `resources/qss/*`, `resources/fonts/*`.
- Port the 57 icon names from `legacy-gtk/icons.c` to `drawIcon(QPainter&, name, size, dark)`. Use a lookup table instead of the `strcmp` chain. Keep the dark-mode lift (luminance below 0.45 → mix 55% toward white). Convert arc angles as in A3. Draw text icons with `QPainterPath::addText` and a bundled font.
- `QIconEngine` with a pixmap cache. Build cursor pixmaps at the screen's device pixel ratio.
- Theme:
  - Light and dark `QPalette` from the `UiPalette` table.
  - QSS for the ribbon gradient, group labels, the blue File button `#1E5BB8`, checked buttons and the status bar.
  - Auto mode uses `QStyleHints::colorScheme` and `colorSchemeChanged`. On Linux, when that reports Unknown, fall back to the `PlatformServices` portal reader. Light and Dark call `setColorScheme`.
  - `Theme=auto|light|dark` setting.
- Load the bundled fonts (D10).

**A9: Platform services** — owns `src/platform/*`.
- Linux:
  - Wallpaper through the `org.freedesktop.portal.Wallpaper` `SetWallpaperFile` call (QtDBus), falling back to `gsettings` through `QProcess`. This fixes the Flatpak limitation listed in the README.
  - E-mail with `xdg-email --attach`.
  - Scan with `scanimage --format=png` run **asynchronously** through `QProcess`, with arguments passed as a list and no shell quoting.
  - Read `color-scheme` from the Settings portal and follow `SettingChanged`.
- Windows:
  - Wallpaper with `SystemParametersInfoW(SPI_SETDESKWALLPAPER)` plus the `WallpaperStyle`/`TileWallpaper` registry values.
  - E-mail with `MAPISendMailW`.
  - Scan through WIA, or report `canScan()=false` in the first release (Q3).
- macOS (`.mm`):
  - Wallpaper with `NSWorkspace setDesktopImageURL`.
  - E-mail with `NSSharingService` (compose e-mail).
  - Scan: `canScan()=false` in the first release (Q3).
- When a feature is unavailable, the UI **disables** the item and shows a tooltip, and does not hide it. The ribbon layout then stays the same on every OS.

**A10: Build, CI and packaging** — owns `CMakeLists.txt` (install and deploy parts), `cmake/*`, `.github/workflows/*`, `flatpak/*`, `default.nix`, `shell.nix`, `linpaint.desktop`, `resources/{icons,Info.plist.in,*.rc}`.
- CI matrix:
  - `ubuntu-24.04` and `ubuntu-24.04-arm`, Qt from aqtinstall.
  - `windows-latest` with MSVC.
  - `macos-latest`, arm64 or universal.
  - Every job runs the build, `ctest` with `QT_QPA_PLATFORM=offscreen`, and the `--convert` smoke test. Change that test's input from SVG to PNG, or deploy the svg plugin.
  - Every job also runs the **cross-OS consistency check**: the `golden/qt` hashes must match on all three runners.
- Artifacts:
  - Linux: AppImage built with `linuxdeploy-plugin-qt`, plus a tarball.
  - Windows: zip built with `windeployqt`, including the imageformats and svg plugins. An optional Inno Setup or WiX installer adds file associations.
  - macOS: `.app` built with `macdeployqt`, packed into a DMG. `Info.plist` declares `CFBundleDocumentTypes`.
- App icons: generate `.ico` and `.icns` from `flatpak/org.linpaint.Paint.svg`.
- Flatpak:
  - Runtime `org.kde.Platform`/`Sdk` 6.x matching D3, `buildsystem: cmake-ninja`.
  - Drop the gvfs talk-names. Tighten `--filesystem=home`, because Qt uses the file chooser portal inside Flatpak (keep `xdg-pictures` for recent files).
  - Move the CI container to the KDE image.
- Nix: `cmake`, `ninja`, `qt6.qtbase`, `qt6.qtimageformats`, `qt6.qtsvg`, `qt6.wrapQtAppsHook`.
- Desktop file and metainfo: `Categories=…;Qt;`, new description text, a 7.0 release entry.
- Release job: collect `*.tar.gz`, `*.AppImage`, `*.flatpak`, `*.zip` and `*.dmg`.

### Wave 2 — UI (5 agents in parallel)

Wave 2 may start as soon as W0 merges. It codes against the stubs. Interactive checks give full results only after the A1–A7 merges.

**B1: Main window, actions, File menu, QAT** — owns `ui/mainwindow.*`, `ui/actions.cpp`, `ui/ribbon/filemenu.*`, `ui/ribbon/qat.*`, `ui/clipboard.*`.
- Window size from `QScreen::availableGeometry`. The start canvas is 80% of it, minus 60 and 230, with a floor of 320×240. The `BMPWidth` and `BMPHeight` settings override this, except values above 5000.
- Title is "name - Paint".
- Close prompt and drag-and-drop open.
- Clipboard: copy an image; paste an image, or else the first file URL; paste at the top-left of the visible area; a larger paste grows the canvas.
- **Shortcuts** (legacy `main.c:1470–1534`):
  - All of them are `QAction` shortcuts.
  - When the text tool is active, Ctrl+B/I/U and the editing keys go to the tool first. Use a `QShortcut` context or an event filter on the canvas.
  - No shortcuts fire while a line edit has focus.
  - Alt+F4 exits.
- File menu: New, Open, Save, Save as (submenu), Print (submenu), Scanner, E-mail, Wallpaper (submenu), Properties, About, Recent pictures (9), Exit.
- QAT: Save, Undo, Redo.

**B2: Home tab** — owns `ui/ribbon/hometab.*`, `ui/ribbon/galleries.*`.
- Clipboard group, Image group (select menu, transparent toggle, crop, resize, rotate/flip menu), Tools in a 3×2 grid.
- Brushes gallery (with previews), Shapes gallery (8 per row), Outline/Fill media menus, Size gallery (rebuilt each time it opens).
- Colours group: Colour 1/2 boxes, 10×3 palette (right-click sets colour 2), Edit colours.

**B3: View and Text tabs, status bar, thumbnail, full screen** — owns `ui/ribbon/viewtab.*`, `ui/ribbon/texttab.*`, `ui/statusbar.*`, `ui/thumbnail.*`, `ui/fullscreen.*`.
- View tab: zoom in/out/100%; rulers, gridlines and status-bar toggles; full screen; thumbnail; the Theme radio group.
- Text tab: contextual tab, shown when `textEditingChanged(true)`.
  - Font family from `QFontDatabase::families()`. Fall back from Calibri to bundled Carlito.
  - Sizes 8–72; Bold, Italic, Underline and Strike-through; Opaque or Transparent background.
- Status bar: position, selection size, image size, file size (`QLocale::formattedDataSize`), zoom label, and a slider on a log₂ scale with −/+ buttons.
- Thumbnail window: shows the visible-area rectangle; click and drag to scroll.
- Full screen: black background, image fitted and never enlarged; any key or click closes it.

**B4: Canvas view** — owns `ui/canvasview.*`, `ui/rulers.*`.
- A `QAbstractScrollArea` with `setViewportMargins(22,22,0,0)` for the rulers. The image is drawn at a 5 px margin, top-left aligned.
- Zoom presets 12.5–800%. Keep the anchor point fixed: set the range, then the value.
- Ctrl+wheel: **add up `angleDelta` and step once per 120 units**. This fixes over-zooming on touchpads.
- Paint order:
  1. Workspace fill
  2. Shadow
  3. Image (NEAREST at zoom ≥ 1, smooth below)
  4. Selection
  5. Grid (`grid_step` 1/2/5/10/20/40, dashed {1,1}, `#C0C0C0`/`#808080`)
  6. Tool overlay
  7. Canvas resize handles (5 px, hit radius 7), or the drag preview
- **Snap the grid and handles to device pixels** so they stay sharp at fractional HiDPI scales (125% and 150%).
- Event mapping into `PointerEvent`:
  - Qt sends press, release, double-click, release.
  - On a double-click, call `press(clickCount=1)` and then `press(clickCount=2)`. This copies GTK's press, press, 2BUTTON order, so the polygon vertex count stays the same.
- Leave events reset the mouse position to −1.
- Context menu (`QMenu::exec`) on `contextMenuRequested`.
- Map `CursorKind` to `QCursor`.
- Forward input-method events to the text tool, using `Qt::WA_InputMethodEnabled` and `inputMethodQuery` for the cursor rectangle.
- Rulers: major ticks every 100 px, scaled to stay within 60–160 px on screen; minor ticks at major/10. Labels use the bundled font and are rotated on the vertical ruler. A red marker shows the mouse position.

**B5: Dialogs and print** — owns `ui/dialogs/*`, `ui/print.*`.
- Error box; "Do you want to save changes to X?" with Save, Don't Save and Cancel.
- Properties:
  - Last saved, size on disk, resolution.
  - Units: in, cm or px; the choice persists for the session.
  - Black-and-white with an irreversible-change warning.
  - Default button: 60% of the available screen area.
  - Clamp sizes to `MAX_IMAGE_DIM`.
- Resize and Skew:
  - Percentage (1–500) or pixels.
  - Aspect lock, with a guard against update loops.
  - Skew −89 to 89°.
  - Skip the operation when nothing changed.
  - Report an error if the result is too large.
- Edit colours: `QColorDialog` without alpha. Feed its custom colours from the 10 custom slots.
- About: "6.1-linux" becomes "7.0" (Q4).
- Open and Save As with `QFileDialog` (portal-aware):
  - A type filter list.
  - Add an extension when the name has none.
  - A `.jpg` or `.png` extension overrides the selected type.
  - The default folder is Pictures (`QStandardPaths::PicturesLocation`).
- Print:
  - `QPrinter`, `QPrintDialog`, `QPrintPreviewDialog`, `QPageSetupDialog`.
  - One page. The image prints at its own DPI and shrinks to fit when larger than the page. Centre it horizontally, aligned to the top.
  - Keep the page setup for the session.

### Wave 3 — integration (serial; 1–2 agents)

**I1: Integration and the self-test port**
- Merge in this order: A1 → A5 → A2 → A3 → A4 → A6 → A7 → A8 → A9 → B4 → B1 → B2 → B3 → B5 → A10. Build and run `ctest` after each merge.
- Port `legacy-gtk/selftest.c` to `tests/tst_selftest_sequence.cpp`. It drives the tools through `Editor` with no window.
- Comparison rules:
  - Pixel-exact operations: **exact** match against `golden/legacy`.
  - Antialiased shapes, brushes and text: mean-absolute-difference and maximum-difference thresholds against `golden/legacy`, plus an **exact** match against `golden/qt` on every OS.
  - Text cases: tolerance only, because font rasterisers differ per OS.
- Keep `LINPAINT_SELFTEST=<dir>` working in the app for checks by eye.
- Walk every row of the README feature list on Linux and record the result.

**I2: Cleanup and docs**
- Delete `legacy-gtk/`. Keep `re/`; it contains no GTK code.
- Rewrite the README build section: CMake, Qt 6.12, distro packages, Windows and macOS instructions, the Flatpak runtime. Update the "Sandbox limitations" and "Adapted for Linux" sections for the new platform services.
- Run a final review pass with a reviewer agent over the `qt6-port` diff. Open the PR `qt6-port` → `staging`.

## 7. Parallelism summary

```
W0 ──┬─ A1 A2 A3 A4 A5 A6 A7 A8 A9 A10   (Wave 1, 10 parallel)
     └─ B1 B2 B3 B4 B5                   (Wave 2, 5 parallel; may overlap Wave 1)
                     └──── I1 ──── I2    (Wave 3, after all merge)
```

- The highest useful concurrency is about 15 agents. A practical cap is 8: run A1–A8 first, then A9, A10 and B1–B5 as slots free up.
- Ownership sets are disjoint, and source lists are globbed, so merge conflicts are limited to additive header changes.
- Critical path: W0 → A1 and A5 (Editor and tool dispatch) → B4 (canvas) → I1.

## 8. Agent acceptance checklist (every agent)

- Builds on Linux with no new warnings. Your own files contain no GTK, GLib, cairo or Pango identifiers.
- Unit tests for your module pass headless (`QT_QPA_PLATFORM=offscreen`).
- No changes to files you do not own, except additive changes to frozen headers, each recorded in section 12.
- Each fidelity note in section 9 that applies to your module is handled. Each deliberate change of behaviour is listed in the branch's final commit message.

## 9. Fidelity notes and known risks

| Area | Note |
|---|---|
| Antialiasing | Qt's aliased and antialiased rasterisers differ from cairo at the pixel level. The odd-width +0.5 offsets come from cairo; check each one against Qt's rule (with antialiasing off, Qt shifts 1 px lines). Accept small differences against legacy. Require exact matches across OSes. |
| Fill rule | cairo defaults to winding. `QPainterPath` defaults to odd-even. Always set `Qt::WindingFill`. This matters for the lasso, polygons and the cloud callout. |
| Miter limit | cairo 10 equals Qt `setMiterLimit(5)`. Star tips depend on it. |
| Arcs | cairo uses radians, clockwise on screen. Qt uses degrees, counter-clockwise. Negate both angles. |
| Dashes | Qt dash lengths are in units of pen width. Use cosmetic 1 px pens for the overlay dashes {3,3}, {2,2} and {1,1}. |
| Double-click | See B4. If this is wrong, polygon vertices and text-box behaviour change. |
| Text | UTF-16 indices; Qt rendering differs from Pango. IME preedit is new behaviour. |
| Randomness | Our own PRNG. Airbrush and textures differ from legacy but match on every OS. |
| Middle button | It acts as Right for eraser and zoom. Keep this quirk on purpose. |
| Bug fixes | Uninitialised BMP/GIF palette entries; text selection invisible in opaque mode; touchpad over-zoom; resize cursor leak (disappears with the port). |
| HiDPI | Use `Qt::HighDpiScaleFactorRoundingPolicy::PassThrough`. Nearest-neighbour zoom at fractional scales gives uneven pixel sizes, so snap to device pixels. |
| Theme on Linux | `QStyleHints` follows the portal only through some platform themes. A9 provides a portal fallback. |
| Plugins | TIFF, ICO and SVG need deployed plugins on Windows and macOS. A10 checks for them in CI. |

## 10. Legacy coupling to remove (reference)

- `paint.h` `App` mixes document state with `GtkWidget*` handles. Split it into `Editor` state and widget members.
- `tool_press`, `tool_motion` and `tool_release` take `guint` GDK state. `tool_key` takes `GdkEventKey*`. `show_context_menu` takes `GdkEventButton*`. All are replaced by `input.h`.
- Tool code calls `canvas_redraw`, `update_ui`, `update_status`, `thumb_refresh`, `show_text_tab`, `set_color` and `error_dialog`. Replace these with `Editor` signals.
- `canvas.c:235` writes a `GtkLabel` directly. The zoom-tool preview reads `GtkScrolledWindow` adjustments. Both move to `ViewInfo`.

## 11. Open questions (answer before Wave 0)

- **Q1** Does the repo have a `staging` branch to base `qt6-port` on and to target with the PR? If it does not, which branch?
- **Q2** Should the port bundle the Carlito and Selawik fonts (D10)? The alternative is system fonts, which look less consistent.
- **Q3** Should scanning on Windows (WIA) and macOS (ImageCaptureCore) be in the first release, or appear disabled until later?
- **Q4** Version number and app ID: 7.0 and keep `org.linpaint.Paint`?

## 12. Changelog of contract changes

- 2026-12-01, orchestrator: repository workflow is local-only. There is no `staging` branch and no remote; work happens on `qt6-port` (branched from `main`) with agent branches merged locally. The final PR step does not apply.
- 2026-12-01, orchestrator: the fork uses the application id `io.github.jpsutton.Linpaint` instead of `org.linpaint.Paint` (D12 overridden by the user). The binary and display name stay `linpaint` / `Paint`.
- 2026-12-01, A1: `undo.h` adds `QImage takePending()`; `imageops.h` adds `cropImage`, `resizeCanvasImage`, `monochromeImage`.
- 2026-12-01, A3: `shapetable.h` exposes the ordered shape template table and name lookup; `shapepath.h` adds the unit/mapped path helpers with device-space rounding for the rounded rectangle.
- 2026-12-01, A5: `tool.h` adds the shared `toolpixels::plotSquare` and `toolpixels::plotLine` helpers.
- 2026-12-01, A7: `settings.h` adds `readSettings`/`writeSettings` and text-style fields; `toolstate.h` adds `bmpWidth` and `bmpHeight`.
- 2026-12-01, A8: `icons.h` adds `iconNames()` and `iconCacheKey()`; `cursors.h` adds `cursorHotspot()` and `cursorPixmap()`; `theme.h` adds `loadBundledFonts()`, `uiFontFamily()`, `textFontFamily()` and `themeStyleSheet()`.
- 2026-12-01, integration: palette entries that the legacy writer left uninitialised are zeroed deliberately, so BMP/GIF output differs from the legacy bytes only in unused palette slots. Decoded pixels are identical.
- 2026-12-01, integration: text rendering is tolerance-only against the legacy goldens and excluded from the exact cross-OS golden hash, because font rasterisers differ per OS. Shapes and brushes remain exact against `golden/qt`.

## 13. Effort

- Agent time: Wave 0 takes about one agent session. Each Wave 1 and Wave 2 agent takes about one session. Wave 3 takes one to two sessions.
- Wall-clock time depends mostly on CI: installing Qt on the Windows and macOS runners, and the three-OS matrix for each integration build.
- Human time:
  - Manual QA on real Windows and macOS machines: printing to a physical printer, setting the wallpaper, e-mail clients, HiDPI monitors.
  - An Apple Developer certificate for signing and notarisation; Windows code signing is optional.
  - A Flathub submission, if wanted.

## 14. Status (2026-12-01)

The port is implemented on `qt6-port` in this repository:

- All Wave 1 and Wave 2 modules are present under `src/core`, `src/ui`, `src/platform` and `src/app`.
- The legacy GTK sources are deleted. `check-no-gtk` enforces that no GTK/GDK/GLib/cairo/Pango identifier remains under `src/`.
- The legacy self-test sequence is ported and compared against `tests/golden/legacy/selftest`; `LINPAINT_SELFTEST=<dir>` still works in the app.
- A clean Linux Release build has no warnings and all 15 CTest targets pass, including the GUI self-test hook.
- Linux platform services are implemented. Windows and macOS services are implemented but could not be compiled on this Linux machine; CI is the first real check for them.
- Scanning on Windows and macOS remains disabled in the first release (Q3). Wallpaper, e-mail and colour-scheme detection are implemented.
- The Windows and macOS packages, Flatpak, Nix and GitHub workflows are written but unverified locally: CI runners, signing and physical hardware are needed.
- The application id is `io.github.jpsutton.Linpaint`; the binary and display name remain `linpaint` / `Paint`.
