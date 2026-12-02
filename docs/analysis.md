# How the original was analysed

This analysis is linpaint's, by Akshay Gopinath; its scripts are in [`re/`](../re).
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
