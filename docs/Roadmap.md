# Qotik roadmap

## Qotik::Gui

The first release target is a Windows window that accepts input and draws
text and custom shapes. **M4 completes the minimum API for starting
Qotik::Widgets.** The planned library covers widget trees, styles, layouts
and controls. See the [widget design](Architecture.md#widget-design) for
how simple controls share the same MVC approach.

Follow the tables in order. A check mark identifies a completed feature. P0 covers
the Windows minimum, P1 extends drawing and adds Linux support, and P2
covers later capabilities. IDs follow the [project-wide sequence](../AGENTS.md#features).

### Design constraints

- Keep the public API platform-independent and compatible with C++11.
  Share geometry and arithmetic through templates. Keep geometry in Gui.
- Use one Core event loop for GUI events, timers and repaint requests.
  Gui creates no worker threads, locks or blocking waits of its own.
- Select native implementations at build time. Start with Win32, Direct2D,
  DirectWrite and WIC. Use X11, Cairo and Pango for the first Linux port.
  Delegate rasterization, font handling and buffering to platform facilities
  wherever practical.
- Support static and shared builds. Minimize allocations and track binary
  size. Include relevant tests, examples and Doxygen updates with each feature.

### M1 · Library and geometry · P0

| Feature | Deliverable |
|---|---|
| GUI-001 ✓ | Provide an installable `Qotik::Gui` target with automatic module registration, startup, shutdown and symbol exports. |
| GEOMETRY-002 ✓ | Implement `BasicPoint<T>`, `BasicSize<T>`, `BasicRect<T>` and `BasicMargins<T>` with integer and floating-point aliases, arithmetic and explicit narrowing conversions. |

### M2 · Interactive native window · P0

| Feature | Deliverable |
|---|---|
| DISPATCH-003 ✓ | Integrate Win32 message dispatch with Core tasks, wakeups and timer deadlines in the existing event loop. |
| WINDOW-004 ✓ | Create, show, hide, move, resize and close a native window. |
| EVENTS-005 ✓ | Deliver mouse, keyboard, focus, resize and close events to the window. |
| REPAINT-006 ✓ | Coalesce `update()` requests and deliver a deferred `PaintEvent` for the affected area. |

### M3 · Basic drawing · P0

| Feature | Deliverable |
|---|---|
| COLOR-007 ✓ | Represent RGB and RGBA colors and convert between supported representations. |
| PAINT-008 ✓ | Configure strokes and fills with `Pen` and `Brush`. |
| PAINTER-009 ✓ | Draw with a Direct2D-backed `Painter` supporting save, restore, clipping and translation. |
| SHAPES-010 ✓ | Draw lines, rectangles, rounded rectangles, ellipses and polygons. |

### M4 · Custom shapes and text · P0

| Feature | Deliverable |
|---|---|
| PATH-011 ✓ | Build, fill and stroke arbitrary `PainterPath` contours with arcs and Bézier curves. Test whether a point lies inside a path. |
| FONT-012 ✓ | Select system fonts, measure text with `FontMetrics` and draw aligned UTF-8 text through DirectWrite. |
| TARGET-031 ✓ | Let `Painter` draw through a borrowed `PaintTarget` adapter, starting with `Window`. |

### M5 · Extended drawing · P1

| Feature | Deliverable |
|---|---|
| IMAGE-013 | Load images through WIC, store them in `Image`, scale them and draw them. |
| TRANSFORM-014 | Rotate, scale, shear and map coordinates with affine transformations. |
| GRADIENT-015 | Fill shapes with linear and radial gradients. |
| DPI-016 | Scale windows and drawing when the display or monitor DPI changes. |
| CURSOR-017 | Select and apply system cursors. |
| OFFSCREEN-018 | Adapt `Image` to `PaintTarget` for painting without a visible window. |

### M6 · Linux with X11 · P1

| Feature | Deliverable |
|---|---|
| POLL-019 | Integrate Linux display file descriptors with Core wakeups and timers. |
| X11-020 | Implement native X11 windows and input delivery. |
| CAIRO-021 | Implement the existing `Painter` and `PainterPath` API through Cairo. |
| PANGO-022 | Implement font selection, metrics and text drawing through Pango. |
| CODECS-023 | Load images through system image libraries. |

### M7 · Additional capabilities · P2

| Feature | Deliverable |
|---|---|
| CLIPBOARD-024 | Read and write the system clipboard. |
| ICON-025 | Select icons by size and state. |
| TEXT-026 | Lay out multiline text with wrapping and selection. |
| IME-027 | Support input methods and text composition. |
| WAYLAND-028 | Add native Wayland window and event support. |
| DRAG-029 | Support drag and drop. |
| TOUCH-030 | Deliver touchscreen input. |
