# Qotik roadmap

## Qotik::Gui

The first release target is a Windows window that accepts input and draws
text and custom shapes. **M4 completes the minimum API for starting
Qotik::Widgets.** The library provides widget trees, styles and controls.
Automatic layouts are available in Widgets M6. See the [widget design](Architecture.md#widget-design) for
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
| INSET-075 ✓ | Keep focus rings and control borders inside closed contours with `Painter::strokePathInside()`. |

### M5 · Extended drawing · P1

| Feature | Deliverable |
|---|---|
| IMAGE-013 вњ“ | Load images through WIC, store them in `Image`, scale them and draw them. |
| TRANSFORM-014 вњ“ | Rotate, scale, shear and map coordinates with affine transformations. |
| GRADIENT-015 вњ“ | Fill shapes with linear and radial gradients. |
| DPI-016 вњ“ | Scale windows and drawing when the display or monitor DPI changes. |
| CURSOR-017 вњ“ | Select and apply system cursors. |
| OFFSCREEN-018 вњ“ | Adapt `Image` to `PaintTarget` for painting without a visible window. |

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

## Qotik::Widgets

Use [simple MVC responsibilities](Architecture.md#widget-design). Widgets compose
virtual style primitives. The style has no registry of widget classes. Each
tree shares a window, one Core loop and a painter per pass. Widgets adds no
worker threads, locks or platform APIs. P0 covers M1 through M5.

### M1 · Library and tree · P0

| Feature | Deliverable |
|---|---|
| WIDGETS-032 ✓ | Install and register `Qotik::Widgets` with a dependency on Gui. |
| WIDGET-033 ✓ | Manage parent ownership and safe reparenting in a widget tree. |
| BOUNDS-034 ✓ | Map local coordinates and handle moves and resizes. |
| STATE-035 ✓ | Represent local and inherited visibility and enabled state. |
| HOST-036 ✓ | Host the root widget in one native `WidgetWindow`. |

### M2 · Painting · P0

| Feature | Deliverable |
|---|---|
| RENDER-037 ✓ | Paint the tree in order with a single `Painter`. |
| CLIP-038 ✓ | Isolate painting with local origins and intersected clips. |
| INVALIDATE-039 ✓ | Map damage to the window and coalesce deferred repaints. |
| STACK-040 ✓ | Raise and lower siblings. |

### M3 · Input · P0

| Feature | Deliverable |
|---|---|
| HITTEST-041 ✓ | Find the topmost widget and its `PartId` in one traversal. |
| MOUSE-042 ✓ | Route local mouse and wheel events and track hovered parts. |
| CAPTURE-043 ✓ | Route drags and releases to the original target and handle cancellation. |
| FOCUS-044 ✓ | Manage keyboard focus within a window. |
| KEYBOARD-045 ✓ | Deliver key events and traverse focus with Tab and Shift+Tab. |

### M4 · Styles · P0

| Feature | Deliverable |
|---|---|
| PALETTE-046 ✓ | Define color roles and state-dependent colors. |
| STYLE-047 ✓ | Inherit application and subtree styles. |
| STYLEREG-076 ✓ | Register and apply named drawing styles independently of the palette. |
| METRICS-048 ✓ | Define spacing and size hints. |
| OUTLINE-049 ✓ | Share primitive outlines between painting and hit testing. |
| PRIMITIVES-050 ✓ | Draw panels, buttons, fields, text, indicators, tracks, handles, progress, arrows, focus and separators. |

### M5 · Controls · P0

| Feature | Deliverable |
|---|---|
| LABEL-051 ✓ | Draw text with configurable alignment. |
| PRESSABLE-052 ✓ | Share pointer and keyboard activation through `Pressable`. |
| BUTTON-053 ✓ | Compose a push button from styled primitives. |
| CHECKBOX-054 ✓ | Add checked state and toggle notifications. |
| DEMO-055 ✓ | Demonstrate live style switching in a standalone example. |

### M6 · Layout · P1

| Feature | Deliverable |
|---|---|
| SIZEPOLICY-056 вњ“ | Define size limits and policies. |
| LAYOUT-057 вњ“ | Arrange widgets automatically. |
| BOXLAYOUT-058 вњ“ | Share horizontal and vertical box layout logic. |
| SPACER-059 вњ“ | Support stretch and spacing. |
| GRIDLAYOUT-060 вњ“ | Arrange widgets in a grid. |

### M7 · More controls · P1

| Feature | Deliverable |
|---|---|
| RADIO-061 вњ“ | Group exclusive radio buttons. |
| FRAME-062 вњ“ | Style framed containers. |
| PROGRESS-063 вњ“ | Show progress. |
| SLIDER-064 вњ“ | Drag a slider handle. |
| SCROLL-065 вњ“ | Scroll bars and viewports. |
| LINEEDIT-066 вњ“ | Edit single-line text. |
| COMBOBOX-067 вњ“ | Select from a drop-down list. |

### M8 · Model and view · P2

| Feature | Deliverable |
|---|---|
| ITEMMODEL-068 вњ“ | Define model indices and change notifications. |
| ITEMVIEW-069 вњ“ | Define the shared item view. |
| SELECTION-070 вњ“ | Track selected items. |
| DELEGATE-071 вњ“ | Draw and edit individual items. |
| LISTVIEW-072 вњ“ | Display lists. |
| TABLEVIEW-073 вњ“ | Display tables. |
| TREEVIEW-074 вњ“ | Display trees. |
